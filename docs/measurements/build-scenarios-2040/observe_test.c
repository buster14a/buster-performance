// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Frozen Ninja command shapes and broken receipts qualify counting independently of build timing.
#define _GNU_SOURCE
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <signal.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

typedef struct Case Case;
struct Case
{
    const char* name;
    const char* trace;
    const char* expected;
    bool plan;
};

static unsigned checks;
static unsigned failures;

static void check(bool valid, const char* name)
{
    checks += 1;
    if (!valid)
    {
        failures += 1;
        fprintf(stderr, "observe-test: %s\n", name);
    }
}

static double now(void)
{
    struct timespec value;
    clock_gettime(CLOCK_MONOTONIC, &value);
    return value.tv_sec + value.tv_nsec / 1e9;
}

static bool write_text(const char* path, const char* text)
{
    FILE* file = fopen(path, "w");
    bool valid = file != NULL;
    if (valid)
    {
        valid = fputs(text, file) >= 0;
        valid = fclose(file) == 0 && valid;
    }
    return valid;
}

static void read_text(const char* path, char* text, size_t capacity)
{
    FILE* file = fopen(path, "r");
    text[0] = 0;
    if (file != NULL)
    {
        const size_t size = fread(text, 1, capacity - 1, file);
        text[size] = 0;
        fclose(file);
    }
}

static pid_t spawn(char* const* command, const char* output)
{
    const pid_t child = fork();
    if (child == 0)
    {
        const int file = open(output, O_WRONLY | O_CREAT | O_TRUNC, 0600);
        const int errors = open("/dev/null", O_WRONLY);
        if (file < 0 || errors < 0 || setpgid(0, 0) != 0 || dup2(file, STDOUT_FILENO) < 0 || dup2(errors, STDERR_FILENO) < 0)
        {
            _exit(125);
        }
        close(file);
        close(errors);
        execv(command[0], command);
        _exit(127);
    }
    return child;
}

static int finish(pid_t child)
{
    int result = 125;
    int status;
    const double deadline = now() + 8.0;
    bool finished = false;
    while (child > 0 && !finished && now() < deadline)
    {
        const pid_t waited = waitpid(child, &status, WNOHANG);
        if (waited == child)
        {
            result = WIFEXITED(status) ? WEXITSTATUS(status) : 128 + WTERMSIG(status);
            finished = true;
        }
        else if (waited < 0 && errno != EINTR)
        {
            finished = true;
        }
        else
        {
            const struct timespec pause = { .tv_nsec = 10000000 };
            nanosleep(&pause, NULL);
        }
    }
    if (child > 0 && !finished)
    {
        kill(-child, SIGKILL);
        waitpid(child, &status, 0);
    }
    return result;
}

static void inspect_case(const char* observer, const char* trace, const char* output, Case item)
{
    char text[8192];
    check(write_text(trace, item.trace), "write trace");
    char* command[] = { (char*)observer, item.plan ? "inspect-plan" : "inspect", (char*)trace, NULL };
    const int code = finish(spawn(command, output));
    read_text(output, text, sizeof(text));
    if (item.expected != NULL)
    {
        check(code == 0 && strstr(text, item.expected) != NULL, item.name);
    }
    else
    {
        check(code != 0 && text[0] == 0, item.name);
    }
}

// Test child: leave a TERM-resistant descendant in a new session. The pipe makes cancellation tests
// wait until the nested group exists. Normal work either waits for this child or must be rejected.
static int background(const char* mode, const char* path)
{
    int ready[2];
    int result = 125;
    if (pipe(ready) == 0)
    {
        const pid_t child = fork();
        if (child == 0)
        {
            close(ready[0]);
            if (setsid() < 0 || signal(SIGTERM, SIG_IGN) == SIG_ERR)
            {
                _exit(125);
            }
            FILE* file = fopen(path, "w");
            if (file == NULL)
            {
                _exit(125);
            }
            fprintf(file, "%ld\n", (long)getpid());
            if (fclose(file) != 0 || write(ready[1], "1", 1) != 1)
            {
                _exit(125);
            }
            close(ready[1]);
            for (;;)
            {
                pause();
            }
        }
        close(ready[1]);
        char byte;
        if (child > 0 && read(ready[0], &byte, 1) == 1)
        {
            result = 0;
            if (strcmp(mode, "hold") == 0)
            {
                for (;;)
                {
                    pause();
                }
            }
        }
        close(ready[0]);
    }
    return result;
}

static int adopted_success(void)
{
    int identity[2];
    int result = 125;
    if (pipe(identity) == 0)
    {
        const pid_t intermediate = fork();
        if (intermediate == 0)
        {
            close(identity[0]);
            const pid_t child = fork();
            if (child == 0)
            {
                const pid_t self = getpid();
                _exit(write(identity[1], &self, sizeof(self)) == sizeof(self) ? 0 : 125);
            }
            _exit(child > 0 ? 0 : 125);
        }
        close(identity[1]);
        int status = 0;
        pid_t child = 0;
        if (intermediate > 0 && waitpid(intermediate, &status, 0) == intermediate && WIFEXITED(status) && WEXITSTATUS(status) == 0 &&
            read(identity[0], &child, sizeof(child)) == sizeof(child) && child > 0)
        {
            // The observer must reap this successfully exited adopted child while its primary is
            // still alive, just as a Bash process substitution can outlive its local subshell.
            const double deadline = now() + 5.0;
            while (kill(child, 0) == 0 && now() < deadline)
            {
                const struct timespec pause = { .tv_nsec = 10000000 };
                nanosleep(&pause, NULL);
            }
            result = kill(child, 0) < 0 && errno == ESRCH ? 0 : 125;
        }
        close(identity[0]);
    }
    return result;
}

static void descendant_case(const char* observer, const char* self, const char* work, bool cancel)
{
    char pidfile[PATH_MAX];
    char receipt[PATH_MAX];
    char output[PATH_MAX];
    snprintf(pidfile, sizeof(pidfile), "%s/descendant.pid", work);
    snprintf(receipt, sizeof(receipt), "%s/usage.tsv", work);
    snprintf(output, sizeof(output), "%s/run.log", work);
    unlink(pidfile);
    unlink(receipt);
    char* command[] = { (char*)observer, "run", receipt, "--", (char*)self, cancel ? "hold" : "background", pidfile, NULL };
    const pid_t child = spawn(command, output);
    const double deadline = now() + 5.0;
    long descendant = 0;
    while (child > 0 && descendant == 0 && now() < deadline)
    {
        FILE* file = fopen(pidfile, "r");
        if (file != NULL)
        {
            if (fscanf(file, "%ld", &descendant) != 1)
            {
                descendant = 0;
            }
            fclose(file);
        }
        if (descendant == 0)
        {
            const struct timespec pause = { .tv_nsec = 10000000 };
            nanosleep(&pause, NULL);
        }
    }
    check(descendant > 0 && descendant <= INT_MAX, "descendant became ready");
    if (cancel && child > 0)
    {
        kill(child, SIGTERM);
    }
    const int status = finish(child);
    check(status == (cancel ? 143 : 125), cancel ? "cancellation invalidates result" : "background work invalidates result");
    if (descendant > 0 && descendant <= INT_MAX)
    {
        const bool gone = kill((pid_t)descendant, 0) < 0 && errno == ESRCH;
        check(gone, "nested descendant reaped before observer returns");
        if (!gone)
        {
            kill((pid_t)descendant, SIGKILL);
        }
    }
    char text[8192];
    read_text(receipt, text, sizeof(text));
    check(strstr(text, cancel ? "\n143\t" : "\n125\t") != NULL, "failed resource receipt retained");
    unlink(pidfile);
    unlink(receipt);
    unlink(output);
}

int main(int argc, char** argv)
{
    int result = 2;
    if (argc == 2 && strcmp(argv[1], "adopted-success") == 0)
    {
        result = adopted_success();
    }
    else if (argc == 3 && (strcmp(argv[1], "background") == 0 || strcmp(argv[1], "hold") == 0))
    {
        result = background(argv[1], argv[2]);
    }
    else if (argc == 2)
    {
        char directory[] = "/tmp/buster-observe-test-XXXXXX";
        char* work = mkdtemp(directory);
        char self[PATH_MAX];
        char trace[PATH_MAX];
        char output[PATH_MAX];
        if (work != NULL && realpath(argv[0], self) != NULL)
        {
            snprintf(trace, sizeof(trace), "%s/trace.log", work);
            snprintf(output, sizeof(output), "%s/work.tsv", work);
            const Case cases[] =
            {
                { "empty trace", "", NULL, false },
                { "no-op", "ninja: no work to do.\n", "compiler_invocations\t0\n", false },
                { "compile and link tool", "buster-edge 1/1 /tools/clang tool.c -o /build/comdat\n", "compile_and_link_output\t/build/comdat\n", false },
                { "all drivers", "buster-edge 1/1 clang tool.c -o tool && clang++ tool.o -o helper && clang a.o -o compiler.link\n", "compiler_invocations\t3\n", false },
                { "versioned C++", "buster-edge 1/1 /tools/clang++-23.1.4 -c glue.cpp -o glue.o\n", "compile_output\tglue.o\n", false },
                { "compact chains", "buster-edge 1/1 clang -c a.c -oa.o&&clang -c b.c -ob.o\n", "compiles\t2\n", false },
                { "quoted metacharacters", "buster-edge 1/1 clang -c 'a; b.c' -o 'object && file.o'\n", "compile_output\tobject && file.o\n", false },
                { "option operand is not a source", "buster-edge 1/1 clang -include forced.c main.o -o helper\n", "compile_and_links\t0\n", false },
                { "shrinking restat total", "buster-edge 1/3 :\nbuster-edge 2/2 :\n", "edges\t2\n", false },
                { "regeneration plan", "buster-edge 0/1 cmake --regenerate-during-build -S/source -B/build\n", "edges\t1\n", true },
                { "regeneration outside Ninja 1.11's total", "buster-edge 0/1 cmake --regenerate-during-build -S/source -B/build\nbuster-edge 1/1 clang a.o -o compiler.link\n", "edges\t2\n", false },
                { "regeneration only measured", "buster-edge 0/1 cmake --regenerate-during-build -S/source -B/build\n", NULL, false },
                { "fake regeneration", "buster-edge 0/1 echo --regenerate-during-build /source\n", NULL, true },
                { "zero total", "buster-edge 1/0 clang -c a.c -o a.o\n", NULL, false },
                { "negative ordinal", "buster-edge -1/1 :\n", NULL, false },
                { "signed ordinal", "buster-edge +1/1 :\n", NULL, false },
                { "overflowing total", "buster-edge 1/4294967297 :\n", NULL, false },
                { "missing command", "buster-edge 1/1 \n", NULL, false },
                { "missing output", "buster-edge 1/1 clang -c a.c\n", NULL, false },
                { "missing output argument", "buster-edge 1/1 clang -c a.c -o && :\n", NULL, false },
                { "empty output", "buster-edge 1/1 clang -c a.c -o ''\n", NULL, false },
                { "duplicate output option", "buster-edge 1/1 clang -c a.c -o a.o -o b.o\n", NULL, false },
                { "duplicate output identity", "buster-edge 1/2 clang -c a.c -o a.o\nbuster-edge 2/2 clang -c b.c -o a.o\n", NULL, false },
                { "incomplete trace", "buster-edge 1/2 :\n", NULL, false },
                { "unfinished quote", "buster-edge 1/1 clang -c 'a.c\n", NULL, false },
                { "dangling escape", "buster-edge 1/1 clang -c a.c -o a\\\n", NULL, false },
                { "response file hidden commands", "buster-edge 1/1 clang @arguments.rsp\n", NULL, false },
                { "unknown launcher", "buster-edge 1/1 env clang -c a.c -o a.o\n", NULL, false },
                { "unknown CMake launcher", "buster-edge 1/1 cmake -E env clang -c a.c -o a.o\n", NULL, false },
                { "background command", "buster-edge 1/1 clang -c a.c -o a.o &\n", NULL, false },
                { "pipeline command", "buster-edge 1/1 clang -c a.c -o a.o | cat\n", NULL, false },
                { "shell expansion", "buster-edge 1/1 $(echo clang) -c a.c -o a.o\n", NULL, false },
                { "dangling chain", "buster-edge 1/1 clang -c a.c -o a.o &&\n", NULL, false },
                { "failed edge", "buster-edge 1/1 clang -c a.c -o a.o\nFAILED: a.o\n", NULL, false },
                { "Ninja failure", "buster-edge 1/1 :\nninja: error: bad graph\n", NULL, false },
                { "interrupted Ninja", "buster-edge 1/1 :\nninja: build stopped: interrupted by user.\n", NULL, false },
                { "duplicate no-op", "ninja: no work to do.\nninja: no work to do.\n", NULL, false },
                { "edge after no-op", "ninja: no work to do.\nbuster-edge 1/1 :\n", NULL, false },
                { "no-op after actual work", "buster-edge 1/1 :\nninja: no work to do.\n", NULL, false },
                { "TSV delimiter in output", "buster-edge 1/1 clang -c a.c -o 'bad\tname.o'\n", NULL, false },
                { "post-link command count", "buster-edge 1/1 cmake -DINPUT=a -P BusterPostLink.cmake && cmake -DINPUT=b -P BusterPostLink.cmake\n", "post_links\t2\n", false },
                { "post-link bake from before buster#5396", "buster-edge 1/1 cmake -DBAKE=1 -P BusterPostLink.cmake\n", NULL, false }
            };
            for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); i += 1)
            {
                inspect_case(argv[1], trace, output, cases[i]);
            }
            unlink(trace);
            char* absent[] = { argv[1], "inspect", trace, NULL };
            check(finish(spawn(absent, output)) != 0, "missing trace rejected");
            char receipt[PATH_MAX];
            snprintf(receipt, sizeof(receipt), "%s/adopted.tsv", work);
            char* adopted[] = { argv[1], "run", receipt, "--", self, "adopted-success", NULL };
            check(finish(spawn(adopted, output)) == 0, "successful transient adopted children are accounted");
            unlink(receipt);
            descendant_case(argv[1], self, work, false);
            descendant_case(argv[1], self, work, true);
            unlink(output);
            check(rmdir(work) == 0, "test directory removed");
            printf("Build observer: %u checks, %u failures\n", checks, failures);
            result = failures == 0 ? 0 : 1;
        }
    }
    return result;
}
