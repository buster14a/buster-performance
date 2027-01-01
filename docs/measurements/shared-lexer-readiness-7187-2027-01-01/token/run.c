// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// One run per mode. Accept Buster's invocation as argv so the same relation
// can be used on separate executables and on a disposable joined program.
#define BUSTER_PROBE_RUN 1
#include "judge.c"

typedef struct Invocation Invocation;
struct Invocation
{
    char* word[64];
    size_t count;
};

static void append(Invocation* cmd, char* word)
{
    if (cmd->count + 1 >= sizeof(cmd->word) / sizeof(*cmd->word))
    {
        fputs("too many arguments\n", stderr);
        exit(2);
    }
    cmd->word[cmd->count++] = word;
    cmd->word[cmd->count] = NULL;
}

static int execute(const Invocation* cmd, const char* output, const char* diagnostic, FILE* log)
{
    for (size_t i = 0; i < cmd->count; i += 1)
    {
        fprintf(log, "%s\t", cmd->word[i]);
    }
    const pid_t child = fork();
    if (child == 0)
    {
        const int out = open(output, O_WRONLY | O_CREAT | O_EXCL, 0600);
        const int err = open(diagnostic, O_WRONLY | O_CREAT | O_EXCL, 0600);
        if (out >= 0 && err >= 0 && dup2(out, STDOUT_FILENO) >= 0 && dup2(err, STDERR_FILENO) >= 0)
        {
            close(out);
            close(err);
            alarm(15);
            execvp(cmd->word[0], cmd->word);
        }
        _exit(127);
    }
    int status = 0;
    pid_t got;
    do
    {
        got = child > 0 ? waitpid(child, &status, 0) : -1;
    }
    while (got < 0 && child > 0 && errno == EINTR);
    const int rc = child <= 0 || got != child ? -1 : WIFEXITED(status) ? WEXITSTATUS(status) : 128 + WTERMSIG(status);
    fprintf(log, "out=%s\terr=%s\trc=%d\n", output, diagnostic, rc);
    return rc;
}

static void common(Invocation* cmd, char* option, char* define)
{
    append(cmd, option);
    append(cmd, define);
    append(cmd, "-std=c17");
    append(cmd, "-nostdinc");
}

static bool nonempty(const char* path)
{
    struct stat s;
    return stat(path, &s) == 0 && S_ISREG(s.st_mode) && s.st_size > 0;
}

static int run(int argc, char** argv, FILE* log)
{
    char* const level = argv[1];
    char* const source = argv[2];
    char* const define = !strcmp(level, "-O0") ? "-DPROBE_LEVEL=0" : "-DPROBE_LEVEL=2";
    bool valid = true;
    for (int i = 0; i < 2; i += 1)
    {
        Invocation cmd = { 0 };
        append(&cmd, argv[3 + i]);
        common(&cmd, level, define);
        append(&cmd, "-pedantic-errors");
        append(&cmd, "-Werror");
        append(&cmd, source);
        Invocation check = cmd;
        append(&check, "-fsyntax-only");
        const int syntax = execute(&check, i ? "gcc.syntax" : "clang.syntax", i ? "gcc.check" : "clang.check", log);
        append(&cmd, "-E");
        append(&cmd, "-P");
        const int pp = execute(&cmd, i ? "gcc.i" : "clang.i", i ? "gcc.err" : "clang.err", log);
        valid = valid && syntax == 0 && pp == 0;
    }
    int rc = 2;
    if (valid)
    {
        Invocation driver = { 0 };
        for (int i = 5; i < argc; i += 1)
        {
            append(&driver, argv[i]);
        }
        common(&driver, level, define);
        append(&driver, "--no-demand");
        append(&driver, "-c");
        append(&driver, source);
        append(&driver, "-o");
        append(&driver, "unit.o");
        const int compile = execute(&driver, "buster.trace", "buster.err", log);
        if (compile == 0 && nonempty("unit.o"))
        {
            char* files[] = {
                "judge",
                "clang.i",
                "gcc.i",
                "buster.trace",
            };
            rc = compare(4, files);
        }
        else
        {
            printf("BUSTER FAILED rc=%d\n", compile);
        }
    }
    else
    {
        puts("TRIAGE reference rejection or invocation failure");
    }
    return rc;
}

int main(int argc, char** argv)
{
    int rc = 2;
    if (argc < 6 || (strcmp(argv[1], "-O0") != 0 && strcmp(argv[1], "-O2") != 0))
    {
        fputs("usage (fresh empty cwd): run -O0|-O2 input.c clang gcc driver [driver-args...]\n", stderr);
    }
    else
    {
        FILE* const log = fopen("commands.tsv", "wx");
        if (log == NULL)
        {
            perror("commands.tsv");
        }
        else
        {
            if (!tf_path_exists("unit.o"))
            {
                rc = run(argc, argv, log);
            }
            if (fclose(log) != 0)
            {
                rc = 2;
            }
        }
    }
    return rc;
}
