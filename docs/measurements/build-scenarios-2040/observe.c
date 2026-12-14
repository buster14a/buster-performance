// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Benchmarks use wait4's command-tree CPU and largest individual RSS, and Ninja's own edge receipts.
#define _GNU_SOURCE
#include <ctype.h>
#include <errno.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/resource.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

enum
{
    TOKEN_CAPACITY = 65536
};

static double wall_seconds(struct timespec value)
{
    return value.tv_sec + value.tv_nsec / 1e9;
}

static double cpu_seconds(struct timeval value)
{
    return value.tv_sec + value.tv_usec / 1e6;
}

static int run(const char* receipt, char** command)
{
    struct timespec start;
    struct timespec end;
    struct rusage usage;
    int status = 0;
    int result = 125;
    if (clock_gettime(CLOCK_MONOTONIC, &start) == 0)
    {
        const pid_t child = fork();
        if (child == 0)
        {
            execvp(command[0], command);
            perror(command[0]);
            _exit(127);
        }
        if (child > 0)
        {
            pid_t waited;
            do
            {
                waited = wait4(child, &status, 0, &usage);
            }
            while (waited < 0 && errno == EINTR);
            if (waited == child && clock_gettime(CLOCK_MONOTONIC, &end) == 0)
            {
                result = WIFEXITED(status) ? WEXITSTATUS(status) : 128 + WTERMSIG(status);
                FILE* file = fopen(receipt, "w");
                if (file != NULL)
                {
                    fprintf(file, "exit\twall_s\tuser_s\tsystem_s\tmax_process_rss_kib\n"
                                  "%d\t%.9f\t%.6f\t%.6f\t%ld\n", result, wall_seconds(end) - wall_seconds(start),
                            cpu_seconds(usage.ru_utime), cpu_seconds(usage.ru_stime), usage.ru_maxrss);
                    if (fclose(file) != 0)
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

// Use the running Ninja's numbered verbose edge lines, not a length difference on .ninja_log. Ninja can
// compact its log and can report multiple outputs for one edge. Only compiler driver commands with -c are
// counted as compiles. The compiled outputs named by -o are the identity, including IR and native parts.
static const char* word(const char* cursor, char* token, size_t capacity)
{
    size_t length = 0;
    char quote = 0;
    while (isspace((unsigned char)*cursor))
    {
        cursor += 1;
    }
    while (*cursor != 0 && (quote != 0 || !isspace((unsigned char)*cursor)))
    {
        char byte = *cursor++;
        if (byte == quote)
        {
            quote = 0;
        }
        else if (quote == 0 && (byte == '\'' || byte == '"'))
        {
            quote = byte;
        }
        else if (length + 1 < capacity)
        {
            if (byte == '\\' && quote != '\'' && *cursor != 0)
            {
                byte = *cursor++;
            }
            token[length++] = byte;
        }
        else
        {
            return NULL;
        }
    }
    token[length] = 0;
    return quote == 0 ? cursor : NULL;
}

static const char* filename(const char* path)
{
    const char* slash = strrchr(path, '/');
    return slash == NULL ? path : slash + 1;
}

static bool driver(const char* token)
{
    const char* name = filename(token);
    return strcmp(name, "clang") == 0 || strcmp(name, "clang++") == 0 || strncmp(name, "clang-", 6) == 0;
}

typedef struct Counts Counts;
struct Counts
{
    unsigned edges;
    unsigned compiles;
    unsigned links;
    unsigned post_links;
    unsigned bakes;
    unsigned dirty_reasons;
};

static bool record_driver(const char* cursor, Counts* counts)
{
    char output[TOKEN_CAPACITY] = "";
    char token[TOKEN_CAPACITY];
    bool compile = false;
    cursor = word(cursor, token, sizeof(token));
    while (cursor != NULL && token[0] != 0 && strcmp(token, "&&") != 0 && strcmp(token, ";") != 0)
    {
        if (strcmp(token, "-c") == 0)
        {
            compile = true;
        }
        if (strcmp(token, "-o") == 0)
        {
            cursor = word(cursor, output, sizeof(output));
        }
        if (cursor != NULL)
        {
            cursor = word(cursor, token, sizeof(token));
        }
    }
    if (compile && output[0] != 0)
    {
        printf("compile_output\t%s\n", output);
        counts->compiles += 1;
    }
    else if (strcmp(filename(output), "compiler.link") == 0)
    {
        printf("link_output\t%s\n", output);
        counts->links += 1;
    }
    return cursor != NULL && (!compile || output[0] != 0);
}

static bool record_edge(const char* cursor, Counts* counts)
{
    char token[TOKEN_CAPACITY];
    bool command = true;
    bool post_link = false;
    bool bake = false;
    bool valid = true;
    for (cursor = word(cursor, token, sizeof(token)); valid && cursor != NULL && token[0] != 0;
         cursor = word(cursor, token, sizeof(token)))
    {
        if (command && driver(token))
        {
            valid = record_driver(cursor, counts);
        }
        if (strcmp(filename(token), "BusterPostLink.cmake") == 0)
        {
            post_link = true;
        }
        bake |= strcmp(token, "-DBAKE=1") == 0;
        // Skip a cache launcher to read the Clang command it wraps.
        command = strcmp(token, "&&") == 0 || strcmp(filename(token), "ccache") == 0;
    }
    counts->post_links += post_link;
    counts->bakes += post_link && bake;
    return valid && cursor != NULL;
}

static int inspect(const char* trace)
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
        unsigned ordinal;
        int length = 0;
        if (strncmp(line, "ninja explain: ", 15) == 0)
        {
            counts.dirty_reasons += 1;
        }
        else if (strcmp(line, "ninja: no work to do.\n") == 0)
        {
            no_work = true;
        }
        else if (strncmp(line, "buster-edge ", 12) == 0)
        {
            const int parsed = sscanf(line, "buster-edge %u/%u %n", &ordinal, &scheduled, &length);
            valid = parsed == 2 && length != 0;
            // Ninja prints an actual graph regeneration with zero finished edges. After loading the
            // new graph its normal progress starts at one, with the regeneration in the total.
            if (valid && counts.edges == 0 && ordinal == 0 && scheduled == 1 &&
                strstr(line + length, " --regenerate-during-build ") != NULL)
            {
                regenerated = 1;
            }
            counts.edges += 1;
            valid = valid && ordinal == counts.edges - regenerated && record_edge(line + length, &counts);
        }
    }
    valid = valid && !ferror(file) &&
            (no_work ? counts.edges == regenerated : counts.edges > 0 && counts.edges == scheduled);
    if (valid)
    {
        printf("edges\t%u\ncompiles\t%u\nlinks\t%u\npost_links\t%u\nbakes\t%u\ndirty_reasons\t%u\n",
               counts.edges, counts.compiles, counts.links, counts.post_links, counts.bakes, counts.dirty_reasons);
    }
    else
    {
        fprintf(stderr, "observe: missing or incomplete Ninja trace: %s\n", trace);
    }
    free(line);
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
    else if (argc == 3 && strcmp(argv[1], "inspect") == 0)
    {
        result = inspect(argv[2]);
    }
    else
    {
        fprintf(stderr, "usage: observe run RECEIPT -- COMMAND... | observe inspect NINJA_TRACE\n");
    }
    return result;
}
