// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Benchmarks use wait4's command-tree CPU and largest individual RSS, and Ninja's own edge receipts.
#define _GNU_SOURCE
#include <ctype.h>
#include <dirent.h>
#include <errno.h>
#include <limits.h>
#include <signal.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/resource.h>
#include <sys/prctl.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

enum
{
    BUSTER_TOKEN_CAPACITY = 65536,
    BUSTER_OUTPUT_LIMIT = 8192,
    BUSTER_OUTPUT_BYTES_LIMIT = 8 * 1024 * 1024
};

static double wall_seconds(struct timespec value)
{
    return value.tv_sec + value.tv_nsec / 1e9;
}

static double cpu_seconds(struct timeval value)
{
    return value.tv_sec + value.tv_usec / 1e6;
}

static volatile sig_atomic_t caught_signal;

static void interrupted(int number)
{
    caught_signal = number;
}

static double monotonic_seconds(void)
{
    struct timespec value = { 0 };
    clock_gettime(CLOCK_MONOTONIC, &value);
    return wall_seconds(value);
}

// The same subreaper invariant as buster tools/ci/build-budget.c: a successful command has waited for
// its descendants. Nested process groups (including timeout and Ninja) are not an excuse to leave work
// on the shared host. Adopted children cannot reuse their PIDs until this process has reaped them.
static bool terminate_children(int number)
{
    DIR* directory = opendir("/proc");
    bool valid = directory != NULL;
    if (valid)
    {
        struct dirent* entry;
        while ((entry = readdir(directory)) != NULL)
        {
            char* end;
            const long child = strtol(entry->d_name, &end, 10);
            if (child > 0 && child <= INT_MAX && *end == 0)
            {
                char path[80];
                snprintf(path, sizeof(path), "/proc/%ld/status", child);
                FILE* file = fopen(path, "r");
                if (file != NULL)
                {
                    char line[256];
                    long parent = 0;
                    while (fgets(line, sizeof(line), file) != NULL && sscanf(line, "PPid: %ld", &parent) != 1)
                    {
                    }
                    fclose(file);
                    if (parent == (long)getpid() && number != 0)
                    {
                        if (getpgid((pid_t)child) == (pid_t)child)
                        {
                            kill(-(pid_t)child, number);
                        }
                        kill((pid_t)child, number);
                    }
                }
            }
        }
        closedir(directory);
    }
    return valid;
}

static int run(const char* receipt, char** command)
{
    struct timespec start;
    struct timespec end;
    double user_s = 0;
    double system_s = 0;
    long maxrss = 0;
    int result = 125;
    struct sigaction action = { .sa_handler = interrupted };
    const pid_t parent = getppid();
    bool valid = terminate_children(0) && prctl(PR_SET_CHILD_SUBREAPER, 1) == 0 &&
                 sigaction(SIGINT, &action, NULL) == 0 && sigaction(SIGTERM, &action, NULL) == 0 &&
                 sigaction(SIGHUP, &action, NULL) == 0 && prctl(PR_SET_PDEATHSIG, SIGTERM) == 0 &&
                 clock_gettime(CLOCK_MONOTONIC, &start) == 0;
    if (getppid() != parent)
    {
        caught_signal = SIGTERM;
    }
    if (valid)
    {
        const pid_t child = fork();
        if (child == 0)
        {
            struct sigaction normal = { .sa_handler = SIG_DFL };
            if (setpgid(0, 0) != 0 || sigaction(SIGINT, &normal, NULL) != 0 ||
                sigaction(SIGTERM, &normal, NULL) != 0 || sigaction(SIGHUP, &normal, NULL) != 0)
            {
                _exit(125);
            }
            execvp(command[0], command);
            perror(command[0]);
            _exit(127);
        }
        if (child > 0)
        {
            result = 0;
            if (setpgid(child, child) != 0 && errno != EACCES && errno != ESRCH)
            {
                result = 125;
            }
            bool primary_done = false;
            bool children = true;
            bool stopping = false;
            double deadline = 0;
            while (children)
            {
                if (caught_signal != 0)
                {
                    result = 128 + caught_signal;
                }
                if (result != 0 && !stopping)
                {
                    stopping = true;
                    deadline = monotonic_seconds() + 1.0;
                    if (!terminate_children(caught_signal != 0 ? caught_signal : SIGTERM))
                    {
                        result = 125;
                    }
                }
                if (stopping && monotonic_seconds() >= deadline)
                {
                    if (!terminate_children(SIGKILL))
                    {
                        result = 125;
                    }
                }
                int status = 0;
                struct rusage usage;
                // Poll only during teardown. Polling normal builds would bias tiny no-op timings.
                const pid_t waited = wait4(-1, &status, stopping || primary_done ? WNOHANG : 0, &usage);
                if (waited > 0)
                {
                    user_s += cpu_seconds(usage.ru_utime);
                    system_s += cpu_seconds(usage.ru_stime);
                    if (usage.ru_maxrss > maxrss)
                    {
                        maxrss = usage.ru_maxrss;
                    }
                    if (waited == child)
                    {
                        primary_done = true;
                    }
                    // Shell process substitutions can finish after their local subshell exits while
                    // the primary workload is still running. Reap and account for successful adopted
                    // children; reject a failure, or children still running after the primary exits.
                    const int code = WIFEXITED(status) ? WEXITSTATUS(status) : 128 + WTERMSIG(status);
                    if (result == 0 && code != 0)
                    {
                        result = code;
                    }
                }
                else if (waited < 0 && errno == ECHILD)
                {
                    children = false;
                }
                else if (waited < 0 && errno != EINTR)
                {
                    result = 125;
                }
                else if (waited == 0)
                {
                    if (primary_done && result == 0)
                    {
                        fprintf(stderr, "observe: command left running descendants\n");
                        result = 125;
                    }
                    const struct timespec pause = { .tv_nsec = 10000000 };
                    nanosleep(&pause, NULL);
                }
            }
            if (!primary_done || clock_gettime(CLOCK_MONOTONIC, &end) != 0)
            {
                result = 125;
            }
            else
            {
                if (caught_signal != 0)
                {
                    result = 128 + caught_signal;
                }
                FILE* file = fopen(receipt, "w");
                if (file != NULL)
                {
                    const bool written = fprintf(file, "exit\twall_s\tuser_s\tsystem_s\tmax_process_rss_kib\n"
                                                       "%d\t%.9f\t%.6f\t%.6f\t%ld\n", result,
                                                 wall_seconds(end) - wall_seconds(start), user_s, system_s, maxrss) >= 0;
                    if (fclose(file) != 0 || !written)
                    {
                        result = 125;
                    }
                }
                else
                {
                    result = 125;
                }
            }
        }
    }
    return result;
}

// Ninja can compact its log and can report several outputs for one edge. Its numbered verbose lines
// instead identify the executed edges. Count each visible compiler driver, including tool builds that
// compile and link in one invocation. A response file or unsupported shell expansion is not enumerable
// from this trace alone, so reject it instead of silently reporting less build work.
typedef enum TokenKind
{
    TOKEN_END,
    TOKEN_WORD,
    TOKEN_CHAIN
} TokenKind;

static const char* word(const char* cursor, char* token, size_t capacity, TokenKind* kind)
{
    size_t length = 0;
    char quote = 0;
    bool valid = true;
    *kind = TOKEN_END;
    while (isspace((unsigned char)*cursor))
    {
        cursor += 1;
    }
    if (*cursor == ';' || (cursor[0] == '&' && cursor[1] == '&'))
    {
        *kind = TOKEN_CHAIN;
        cursor += *cursor == ';' ? 1 : 2;
    }
    else if (*cursor != 0)
    {
        *kind = TOKEN_WORD;
    }
    while (valid && *kind == TOKEN_WORD && *cursor != 0 && (quote != 0 || !isspace((unsigned char)*cursor)))
    {
        if (quote == 0 && (*cursor == ';' || *cursor == '&'))
        {
            break;
        }
        char byte = *cursor++;
        if (byte == quote)
        {
            quote = 0;
        }
        else if (quote == 0 && (byte == '\'' || byte == '"'))
        {
            quote = byte;
        }
        else if ((quote != '\'' && (byte == '$' || byte == '`')) ||
                 (quote == 0 && (byte == '|' || byte == '<' || byte == '>' || byte == '(' || byte == ')')))
        {
            valid = false;
        }
        else if (length + 1 < capacity)
        {
            if (byte == '\\' && quote != '\'')
            {
                if (*cursor == 0 || *cursor == '\n')
                {
                    valid = false;
                }
                else if (quote == 0 || *cursor == '$' || *cursor == '`' || *cursor == '"' || *cursor == '\\')
                {
                    byte = *cursor++;
                }
            }
            token[length++] = byte;
        }
        else
        {
            valid = false;
        }
    }
    token[length] = 0;
    // A lone '&' is background execution, not a matched, waited command.
    valid = valid && quote == 0 && !(*kind == TOKEN_WORD && length == 0 && *cursor == '&');
    return valid ? cursor : NULL;
}

static const char* filename(const char* path)
{
    const char* slash = strrchr(path, '/');
    return slash == NULL ? path : slash + 1;
}

static bool driver(const char* token)
{
    const char* name = filename(token);
    size_t prefix = 0;
    bool result = false;
    if (strncmp(name, "clang++", 7) == 0)
    {
        prefix = 7;
    }
    else if (strncmp(name, "clang", 5) == 0)
    {
        prefix = 5;
    }
    if (prefix != 0)
    {
        result = name[prefix] == 0;
        if (name[prefix] == '-' && isdigit((unsigned char)name[prefix + 1]))
        {
            const char* suffix = name + prefix + 1;
            while (isdigit((unsigned char)*suffix) || (*suffix == '.' && isdigit((unsigned char)suffix[1])))
            {
                suffix += 1;
            }
            result = *suffix == 0;
        }
    }
    return result;
}

typedef enum OutputKind
{
    OUTPUT_COMPILE,
    OUTPUT_COMPILE_AND_LINK,
    OUTPUT_LINK
} OutputKind;

typedef struct Output Output;
struct Output
{
    OutputKind kind;
    size_t offset;
};

typedef struct Counts Counts;
struct Counts
{
    unsigned edges;
    unsigned compiler_invocations;
    unsigned compiles;
    unsigned compile_and_links;
    unsigned links;
    unsigned post_links;
    unsigned bakes;
    unsigned dirty_reasons;
    unsigned regenerations;
    Output* outputs;
    char* output_bytes;
    size_t output_count;
    size_t output_size;
};

static bool record_output(Counts* counts, OutputKind kind, const char* path)
{
    const size_t size = strlen(path) + 1;
    bool valid = size > 1 && strpbrk(path, "\t\r\n") == NULL && counts->output_count < BUSTER_OUTPUT_LIMIT &&
                 size <= BUSTER_OUTPUT_BYTES_LIMIT - counts->output_size;
    for (size_t i = 0; valid && i < counts->output_count; i += 1)
    {
        if (strcmp(counts->output_bytes + counts->outputs[i].offset, path) == 0)
        {
            valid = false;
        }
    }
    if (valid)
    {
        Output* outputs = realloc(counts->outputs, (counts->output_count + 1) * sizeof(*outputs));
        char* bytes = realloc(counts->output_bytes, counts->output_size + size);
        if (outputs != NULL)
        {
            counts->outputs = outputs;
        }
        if (bytes != NULL)
        {
            counts->output_bytes = bytes;
        }
        valid = outputs != NULL && bytes != NULL;
    }
    if (valid)
    {
        counts->outputs[counts->output_count].kind = kind;
        counts->outputs[counts->output_count].offset = counts->output_size;
        memcpy(counts->output_bytes + counts->output_size, path, size);
        counts->output_count += 1;
        counts->output_size += size;
    }
    return valid;
}

static bool source_input(const char* path)
{
    const char* suffix = strrchr(path, '.');
    return path[0] != '-' && suffix != NULL &&
           (strcmp(suffix, ".c") == 0 || strcmp(suffix, ".cc") == 0 || strcmp(suffix, ".cpp") == 0 ||
            strcmp(suffix, ".cxx") == 0 || strcmp(suffix, ".C") == 0 || strcmp(suffix, ".m") == 0 ||
            strcmp(suffix, ".mm") == 0 || strcmp(suffix, ".s") == 0 || strcmp(suffix, ".S") == 0 ||
            strcmp(suffix, ".bc") == 0 || strcmp(suffix, ".ll") == 0);
}

static bool option_operand(const char* option)
{
    return strcmp(option, "-include") == 0 || strcmp(option, "-imacros") == 0 || strcmp(option, "-I") == 0 ||
           strcmp(option, "-isystem") == 0 || strcmp(option, "-iquote") == 0 || strcmp(option, "-idirafter") == 0 ||
           strcmp(option, "-MF") == 0 || strcmp(option, "-MT") == 0 || strcmp(option, "-MQ") == 0 ||
           strcmp(option, "-x") == 0 || strcmp(option, "-Xclang") == 0 || strcmp(option, "-Xlinker") == 0;
}

static bool record_command(const char** position, Counts* counts)
{
    char token[BUSTER_TOKEN_CAPACITY];
    char output[BUSTER_TOKEN_CAPACITY] = "";
    TokenKind kind;
    const char* cursor = word(*position, token, sizeof(token), &kind);
    bool valid = cursor != NULL && kind == TOKEN_WORD && token[0] != 0;
    if (valid && strcmp(filename(token), "ccache") == 0)
    {
        cursor = word(cursor, token, sizeof(token), &kind);
        valid = cursor != NULL && kind == TOKEN_WORD && driver(token);
    }
    const bool compiler = valid && driver(token);
    const bool cmake = valid && strcmp(filename(token), "cmake") == 0;
    bool compile = false;
    bool source = false;
    bool expect_output = false;
    bool expect_script = false;
    bool expect_operand = false;
    bool post_link = false;
    bool bake = false;
    bool bake_option = false;
    bool regenerate = false;
    while (valid)
    {
        const char* start = cursor;
        cursor = word(cursor, token, sizeof(token), &kind);
        valid = cursor != NULL;
        if (!valid || kind != TOKEN_WORD)
        {
            *position = start;
            break;
        }
        if (expect_output)
        {
            valid = token[0] != 0;
            memcpy(output, token, strlen(token) + 1);
            expect_output = false;
        }
        else if (expect_script)
        {
            post_link |= strcmp(filename(token), "BusterPostLink.cmake") == 0;
            expect_script = false;
        }
        else if (expect_operand)
        {
            expect_operand = false;
        }
        else if (compiler)
        {
            valid = token[0] != '@';
            if (strcmp(token, "-c") == 0)
            {
                compile = true;
            }
            else if (strncmp(token, "-o", 2) == 0)
            {
                valid = valid && output[0] == 0;
                expect_output = token[2] == 0;
                if (!expect_output)
                {
                    memcpy(output, token + 2, strlen(token + 2) + 1);
                }
            }
            else if (option_operand(token))
            {
                expect_operand = true;
            }
            else
            {
                source |= source_input(token);
            }
        }
        else if (cmake)
        {
            if (strcmp(token, "--regenerate-during-build") == 0)
            {
                regenerate = true;
            }
            else if (strcmp(token, "-P") == 0)
            {
                expect_script = true;
            }
            else if (strncmp(token, "-DBAKE=", 7) == 0)
            {
                valid = !bake_option && (strcmp(token + 7, "0") == 0 || strcmp(token + 7, "1") == 0);
                bake_option = true;
                bake = strcmp(token + 7, "1") == 0;
            }
            else if (token[0] != '-' && driver(token))
            {
                valid = false;
            }
        }
        else if (driver(token))
        {
            // An unrecognized launcher can hide a compiler command. Its work is unknown.
            valid = false;
        }
    }
    valid = valid && !expect_output && !expect_script && !expect_operand;
    if (valid && compiler)
    {
        counts->compiler_invocations += 1;
        if (compile)
        {
            valid = record_output(counts, OUTPUT_COMPILE, output);
            counts->compiles += 1;
        }
        else if (strcmp(filename(output), "compiler.link") == 0)
        {
            valid = record_output(counts, OUTPUT_LINK, output);
            counts->links += 1;
        }
        else if (source)
        {
            valid = record_output(counts, OUTPUT_COMPILE_AND_LINK, output);
            counts->compile_and_links += 1;
        }
    }
    if (valid && post_link)
    {
        valid = bake_option;
        counts->post_links += 1;
        counts->bakes += bake;
    }
    counts->regenerations += valid && regenerate;
    return valid;
}

static bool record_edge(const char* cursor, Counts* counts)
{
    char token[BUSTER_TOKEN_CAPACITY];
    TokenKind kind;
    bool valid = true;
    while (valid)
    {
        valid = record_command(&cursor, counts);
        if (valid)
        {
            cursor = word(cursor, token, sizeof(token), &kind);
            valid = cursor != NULL;
            if (!valid || kind == TOKEN_END)
            {
                break;
            }
            valid = kind == TOKEN_CHAIN;
        }
    }
    return valid;
}

static const char* number(const char* cursor, unsigned* value)
{
    bool valid = isdigit((unsigned char)*cursor);
    unsigned result = 0;
    while (valid && isdigit((unsigned char)*cursor))
    {
        const unsigned digit = (unsigned)(*cursor - '0');
        valid = result <= (UINT_MAX - digit) / 10;
        if (valid)
        {
            result = result * 10 + digit;
            cursor += 1;
        }
    }
    *value = result;
    return valid ? cursor : NULL;
}

static int inspect(const char* trace, bool plan)
{
    FILE* file = fopen(trace, "r");
    Counts counts = { 0 };
    char* line = NULL;
    size_t capacity = 0;
    unsigned scheduled = 0;
    unsigned regenerated = 0;
    bool no_work = false;
    bool valid = file != NULL;
    while (valid && getline(&line, &capacity, file) >= 0)
    {
        if (strncmp(line, "ninja explain: ", 15) == 0)
        {
            counts.dirty_reasons += 1;
        }
        else if (strcmp(line, "ninja: no work to do.\n") == 0)
        {
            valid = !no_work && counts.edges == regenerated;
            no_work = true;
        }
        else if (strncmp(line, "FAILED:", 7) == 0 || strncmp(line, "ninja: error:", 13) == 0 ||
                 strncmp(line, "ninja: build stopped:", 21) == 0)
        {
            valid = false;
        }
        else if (strncmp(line, "buster-edge ", 12) == 0)
        {
            unsigned ordinal = 0;
            const char* command = number(line + 12, &ordinal);
            valid = !no_work && command != NULL && *command == '/';
            if (valid)
            {
                command = number(command + 1, &scheduled);
                valid = command != NULL && *command == ' ' && scheduled > 0 && ordinal <= scheduled;
            }
            // Ninja prints an actual graph regeneration with zero finished edges. After loading the
            // new graph its normal progress starts at one, with the regeneration in the total.
            if (valid && counts.edges == 0 && ordinal == 0 && scheduled == 1 &&
                strstr(command, " --regenerate-during-build ") != NULL)
            {
                regenerated = 1;
            }
            valid = valid && counts.edges < UINT_MAX;
            if (valid)
            {
                counts.edges += 1;
                valid = ordinal == counts.edges - regenerated && record_edge(command, &counts);
                valid = valid && counts.regenerations == regenerated;
            }
        }
    }
    valid = valid && !ferror(file) &&
            (no_work ? counts.edges == regenerated :
             (counts.edges > regenerated && counts.edges == scheduled) ||
             (plan && counts.edges == 1 && regenerated == 1 && scheduled == 1));
    if (valid)
    {
        static const char* const names[] = { "compile_output", "compile_and_link_output", "link_output" };
        for (size_t i = 0; i < counts.output_count; i += 1)
        {
            printf("%s\t%s\n", names[counts.outputs[i].kind], counts.output_bytes + counts.outputs[i].offset);
        }
        printf("edges\t%u\ncompiler_invocations\t%u\ncompiles\t%u\ncompile_and_links\t%u\nlinks\t%u\npost_links\t%u\nbakes\t%u\ndirty_reasons\t%u\n",
               counts.edges, counts.compiler_invocations, counts.compiles, counts.compile_and_links,
               counts.links, counts.post_links, counts.bakes, counts.dirty_reasons);
        valid = fflush(stdout) == 0 && !ferror(stdout);
    }
    else
    {
        fprintf(stderr, "observe: missing or incomplete Ninja trace: %s\n", trace);
    }
    free(line);
    free(counts.outputs);
    free(counts.output_bytes);
    if (file != NULL)
    {
        fclose(file);
    }
    return valid ? 0 : 1;
}

int main(int argc, char** argv)
{
    int result = 2;
    if (argc >= 5 && strcmp(argv[1], "run") == 0 && strcmp(argv[3], "--") == 0)
    {
        result = run(argv[2], argv + 4);
    }
    else if (argc == 3 && (strcmp(argv[1], "inspect") == 0 || strcmp(argv[1], "inspect-plan") == 0))
    {
        result = inspect(argv[2], strcmp(argv[1], "inspect-plan") == 0);
    }
    else if (argc == 2 && strcmp(argv[1], "clock") == 0)
    {
        struct timespec value;
        result = clock_gettime(CLOCK_MONOTONIC, &value) == 0 ? 0 : 125;
        if (result == 0)
        {
            const bool written = printf("%.9f\n", wall_seconds(value)) >= 0;
            result = fflush(stdout) == 0 && written ? 0 : 125;
        }
    }
    else
    {
        fprintf(stderr, "usage: observe run RECEIPT -- COMMAND... | observe inspect|inspect-plan NINJA_TRACE | observe clock\n");
    }
    return result;
}
