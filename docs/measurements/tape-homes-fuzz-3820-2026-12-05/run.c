// run.c: the differential for gen.c's programs (buster #3820).
//
//     clang -O2 -o run run.c
//     ./run --buster PATH [--from N] [--count N] [--jobs N] [--out DIR] [--g] [--keep] [--clang PATH]
//           [--pin-offsets] [--ubsan]
//
// For each seed: gen writes the unit; buster compiles it with `-c --tape` (and
// `-g` with --g), clang compiles it at -O0 and at -O2; each object is linked
// with lib.c (clang -O2), run, and the three runs' output and exit status are
// compared.
//
// A seed counts only if the tape path wrote the unit itself. The runner
// creates the file BUSTER_TEST_TAPE_BAILS names, empty, before the compile:
// the driver appends a line to it only when the path leaves the unit to the
// full pipeline (c_checker_driver.c), so it must still exist and be empty
// after. Since an empty file also results if the path is never tried, the
// object's .comment must hold "buster tape" too, which only the tape path
// writes. The compile has no -W option: any -W but -w sends a unit to the full
// pipeline before the tape path reads it.
//
// One line per seed in OUT/results.tsv: the seed, its status and, but for an ok
// seed, a detail, separated by tabs. The statuses:
//   ok            the three runs agree
//   DIFF          buster's run differs from clang's (both clang runs agree)
//   oracle        clang -O0 and clang -O2 disagree: a fault of the generator
//   bail          the tape path left the unit (its reason follows)
//   not-tape      no bail line, but the object isn't the tape path's
//   compile       buster failed to compile the unit
//   dwarf         with --g, llvm-dwarfdump --verify rejected buster's object
//   clang-fail    clang failed to compile or link: a fault of the generator
//   gen-fail      gen failed: a fault of the generator
//   ub            with --ubsan, clang -O1 -fsanitize=undefined's run stopped or
//                 differed from clang -O0's: a fault of the generator
// The sources and binaries of every seed but an ok one are kept in OUT/SEED/
// (a bail's source alone).
// --pin-offsets passes the same switch to gen (see gen.c's pin). --ubsan adds a
// fourth build, clang -O1 with UndefinedBehaviorSanitizer stopping at the
// first report, whose run must match clang -O0's, for a seed whose runs
// otherwise agree or differ only in buster's.

#define _GNU_SOURCE
#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

typedef struct
{
    const char* buster;
    const char* clang;
    const char* dwarfdump;
    const char* source_dir;
    const char* out;
    unsigned long from;
    unsigned long count;
    int jobs;
    int debug;
    int keep;
    int pin_offsets;
    int ubsan;
    int timeout;
} Options;

static Options options;

static char* format(const char* fmt, ...)
{
    va_list arguments;
    va_start(arguments, fmt);
    char* result = NULL;
    if (vasprintf(&result, fmt, arguments) < 0)
    {
        abort();
    }
    va_end(arguments);
    return result;
}

// Runs argv with stdout and stderr sent to the given files (NULL: /dev/null), an extra environment entry, and a
// time limit. Returns the wait status, or -1 when it could not start; *timed_out is set when the limit killed it.
static int run_command(char* const* argv, const char* out_path, const char* err_path, const char* env_entry,
                       int timeout, int* timed_out)
{
    int status = -1;
    *timed_out = 0;
    pid_t pid = fork();
    if (pid == 0)
    {
        setpgid(0, 0);
        int out_fd = open(out_path != NULL ? out_path : "/dev/null", O_WRONLY | O_CREAT | O_TRUNC, 0644);
        int err_fd = open(err_path != NULL ? err_path : "/dev/null", O_WRONLY | O_CREAT | O_TRUNC, 0644);
        int in_fd = open("/dev/null", O_RDONLY);
        if (out_fd < 0 || err_fd < 0 || in_fd < 0)
        {
            _exit(127);
        }
        dup2(in_fd, 0);
        dup2(out_fd, 1);
        dup2(err_fd, 2);
        if (env_entry != NULL)
        {
            putenv((char*)env_entry);
        }
        execvp(argv[0], argv);
        _exit(127);
    }
    if (pid > 0)
    {
        struct timespec start;
        clock_gettime(CLOCK_MONOTONIC, &start);
        int done = 0;
        while (!done)
        {
            pid_t r = waitpid(pid, &status, WNOHANG);
            if (r == pid)
            {
                done = 1;
            }
            else if (r < 0 && errno != EINTR)
            {
                status = -1;
                done = 1;
            }
            else
            {
                struct timespec now;
                clock_gettime(CLOCK_MONOTONIC, &now);
                double elapsed = (double)(now.tv_sec - start.tv_sec) + (double)(now.tv_nsec - start.tv_nsec) * 1e-9;
                if (elapsed > (double)timeout)
                {
                    kill(-pid, SIGKILL);
                    kill(pid, SIGKILL);
                    waitpid(pid, &status, 0);
                    *timed_out = 1;
                    done = 1;
                }
                else
                {
                    struct timespec pause = { 0, 2000000 };
                    nanosleep(&pause, NULL);
                }
            }
        }
    }
    return status;
}

static int succeeded(int status)
{
    return status >= 0 && WIFEXITED(status) && WEXITSTATUS(status) == 0;
}

static char* read_file(const char* path, size_t* length)
{
    char* data = NULL;
    *length = 0;
    FILE* file = fopen(path, "rb");
    if (file != NULL)
    {
        size_t capacity = 1 << 16;
        data = malloc(capacity + 1);
        size_t n;
        while ((n = fread(data + *length, 1, capacity - *length, file)) > 0)
        {
            *length += n;
            if (*length == capacity)
            {
                capacity *= 2;
                data = realloc(data, capacity + 1);
            }
        }
        data[*length] = 0;
        fclose(file);
    }
    return data;
}

static int file_holds(const char* path, const char* needle)
{
    size_t length = 0;
    char* data = read_file(path, &length);
    int found = data != NULL && memmem(data, length, needle, strlen(needle)) != NULL;
    free(data);
    return found;
}

// A run's result as text: its output, then how it ended.
static char* run_program(const char* binary, const char* out_path)
{
    int timed_out = 0;
    char* const argv[] = { (char*)binary, NULL };
    int status = run_command(argv, out_path, NULL, NULL, options.timeout, &timed_out);
    size_t length = 0;
    char* output = read_file(out_path, &length);
    char* ending;
    if (timed_out)
    {
        ending = format("timeout");
    }
    else if (status < 0)
    {
        ending = format("not run");
    }
    else if (WIFSIGNALED(status))
    {
        ending = format("signal %d", WTERMSIG(status));
    }
    else
    {
        ending = format("exit %d", WEXITSTATUS(status));
    }
    char* result = format("%s[%s]", output != NULL ? output : "", ending);
    free(output);
    free(ending);
    return result;
}

static void remove_tree(const char* path)
{
    char* const argv[] = { "rm", "-rf", (char*)path, NULL };
    int timed_out = 0;
    run_command(argv, NULL, NULL, NULL, 60, &timed_out);
}

// The first line of a file, for a bail's reason or a compiler's error.
static char* first_line(const char* path)
{
    size_t length = 0;
    char* data = read_file(path, &length);
    char* result = format("%s", data != NULL ? data : "");
    free(data);
    char* newline = strchr(result, '\n');
    if (newline != NULL)
    {
        *newline = 0;
    }
    for (char* c = result; *c != 0; c += 1)
    {
        if (*c == '\t')
        {
            *c = ' ';
        }
    }
    return result;
}

static void check_seed(unsigned long seed, FILE* results)
{
    char* dir = format("%s/%lu", options.out, seed);
    mkdir(dir, 0755);
    char* source = format("%s/p.c", dir);
    char* bails = format("%s/bails.txt", dir);
    char* bails_entry = format("BUSTER_TEST_TAPE_BAILS=%s", bails);
    char* object = format("%s/p.buster.o", dir);
    char* lib = format("%s/lib.o", options.out);
    char* gen = format("%s/gen", options.out);
    char* status_text = NULL;
    char* detail = format("");
    int timed_out = 0;

    char* seed_text = format("%lu", seed);
    char* const gen_argv[] = { gen, seed_text, options.pin_offsets ? "--pin-offsets" : NULL, NULL };
    int status = run_command(gen_argv, source, NULL, NULL, 60, &timed_out);
    if (!succeeded(status))
    {
        status_text = "gen-fail";
    }

    // buster -c --tape, with an empty bail log that must stay empty.
    if (status_text == NULL)
    {
        FILE* empty = fopen(bails, "w");
        if (empty != NULL)
        {
            fclose(empty);
        }
        char* err = format("%s/buster.err", dir);
        char* const g_argv[] = { (char*)options.buster, "-c", "-g", "--tape", source, "-o", object, NULL };
        char* const plain_argv[] = { (char*)options.buster, "-c", "--tape", source, "-o", object, NULL };
        status = run_command(options.debug ? g_argv : plain_argv, NULL, err, bails_entry, 120, &timed_out);
        struct stat info;
        if (stat(bails, &info) != 0)
        {
            status_text = "not-tape";
            detail = format("the bail log is gone");
        }
        else if (info.st_size != 0)
        {
            status_text = "bail";
            detail = first_line(bails);
        }
        else if (!succeeded(status))
        {
            status_text = "compile";
            detail = timed_out ? format("timeout") : first_line(err);
        }
        else if (!file_holds(object, "buster tape"))
        {
            status_text = "not-tape";
            detail = format("no \"buster tape\" in the object");
        }
        free(err);
    }

    // With -g, buster's DWARF must verify.
    if (status_text == NULL && options.debug)
    {
        char* dump = format("%s/dwarfdump.txt", dir);
        char* const argv[] = { (char*)options.dwarfdump, "--verify", "--quiet", object, NULL };
        status = run_command(argv, dump, dump, NULL, 120, &timed_out);
        if (!succeeded(status))
        {
            status_text = "dwarf";
            detail = first_line(dump);
        }
        free(dump);
    }

    // Link buster's object; compile and link clang's two.
    char* binaries[3] = { format("%s/p.buster", dir), format("%s/p.clang0", dir), format("%s/p.clang2", dir) };
    if (status_text == NULL)
    {
        char* err = format("%s/link.err", dir);
        char* const link_argv[] = { (char*)options.clang, object, lib, "-o", binaries[0], NULL };
        status = run_command(link_argv, NULL, err, NULL, 120, &timed_out);
        if (!succeeded(status))
        {
            status_text = "compile";
            detail = format("link: %s", first_line(err));
        }
        free(err);
    }
    for (int level = 0; level < 2 && status_text == NULL; level += 1)
    {
        char* err = format("%s/clang%d.err", dir, level * 2);
        char* const argv[] = { (char*)options.clang, level == 0 ? "-O0" : "-O2", "-w", source, lib, "-o",
                               binaries[1 + level], NULL };
        status = run_command(argv, NULL, err, NULL, 300, &timed_out);
        if (!succeeded(status))
        {
            status_text = "clang-fail";
            detail = first_line(err);
        }
        free(err);
    }

    // Run the three and compare.
    if (status_text == NULL)
    {
        char* runs[3];
        for (int i = 0; i < 3; i += 1)
        {
            char* out_path = format("%s.out", binaries[i]);
            runs[i] = run_program(binaries[i], out_path);
            free(out_path);
        }
        if (strcmp(runs[1], runs[2]) != 0)
        {
            status_text = "oracle";
        }
        else if (strcmp(runs[0], runs[1]) != 0)
        {
            status_text = "DIFF";
            // The first line that differs, for the summary.
            const char* a = runs[0];
            const char* b = runs[1];
            while (*a != 0 && *a == *b)
            {
                a += 1;
                b += 1;
            }
            while (a > runs[0] && a[-1] != '\n')
            {
                a -= 1;
            }
            const char* end = strchr(a, '\n');
            const char* bracket = strrchr(runs[0], '[');
            detail = format("%.*s %s", end != NULL ? (int)(end - a) : 40, a, bracket != NULL ? bracket : "");
        }
        else if (strstr(runs[1], "[exit 0]") == NULL)
        {
            status_text = "oracle";
            detail = format("clang's runs didn't exit 0");
        }
        else
        {
            status_text = "ok";
        }
        // With --ubsan, the program must run clean under clang's UB checks: any report stops it with exit 1.
        if (options.ubsan && (strcmp(status_text, "ok") == 0 || strcmp(status_text, "DIFF") == 0))
        {
            char* ubsan = format("%s/p.ubsan", dir);
            char* err = format("%s/ubsan.err", dir);
            char* const argv[] = { (char*)options.clang, "-O1", "-w", "-fsanitize=undefined", "-fno-sanitize=function",
                                   "-fno-sanitize-recover=all", source, lib, "-o", ubsan, NULL };
            status = run_command(argv, NULL, err, NULL, 300, &timed_out);
            if (!succeeded(status))
            {
                status_text = "clang-fail";
                detail = first_line(err);
            }
            else
            {
                char* out_path = format("%s.out", ubsan);
                char* run = run_program(ubsan, out_path);
                if (strcmp(run, runs[1]) != 0)
                {
                    status_text = "ub";
                    detail = format("clang -fsanitize=undefined's run differs from clang -O0's");
                }
                free(run);
                free(out_path);
            }
            free(err);
            free(ubsan);
        }
        for (int i = 0; i < 3; i += 1)
        {
            free(runs[i]);
        }
    }

    // An ok seed has no detail, and its line no trailing tab.
    fprintf(results, "%lu\t%s%s%s\n", seed, status_text, detail[0] != 0 ? "\t" : "", detail);
    fflush(results);
    if (strcmp(status_text, "ok") == 0 && !options.keep)
    {
        remove_tree(dir);
    }
    else if (strcmp(status_text, "bail") == 0 && !options.keep)
    {
        // A bail keeps its source alone.
        for (int i = 0; i < 3; i += 1)
        {
            unlink(binaries[i]);
        }
    }
    for (int i = 0; i < 3; i += 1)
    {
        free(binaries[i]);
    }
    free(dir);
    free(source);
    free(bails);
    free(bails_entry);
    free(object);
    free(lib);
    free(gen);
    free(seed_text);
    free(detail);
}

// Whether a line of results.tsv (seed, status, then a detail unless the seed is ok) has the status.
static int has_status(const char* line, const char* status)
{
    const char* tab = strchr(line, '\t');
    size_t n = strlen(status);
    return tab != NULL && strncmp(tab + 1, status, n) == 0 && (tab[1 + n] == '\t' || tab[1 + n] == '\n');
}

static void usage(void)
{
    fprintf(stderr, "usage: run --buster PATH [--from N] [--count N] [--jobs N] [--out DIR] [--g] [--keep]\n"
                    "           [--clang PATH] [--dwarfdump PATH] [--source DIR] [--timeout SECONDS]\n"
                    "           [--pin-offsets] [--ubsan]\n");
    exit(2);
}

int main(int argc, char** argv)
{
    options.clang = "clang";
    options.dwarfdump = "llvm-dwarfdump";
    options.source_dir = ".";
    options.out = "fuzz-out";
    options.from = 1;
    options.count = 100;
    options.jobs = 0;
    options.timeout = 20;
    for (int i = 1; i < argc; i += 1)
    {
        const char* a = argv[i];
        const char* value = i + 1 < argc ? argv[i + 1] : NULL;
        if (strcmp(a, "--buster") == 0 && value != NULL)
        {
            options.buster = value;
            i += 1;
        }
        else if (strcmp(a, "--clang") == 0 && value != NULL)
        {
            options.clang = value;
            i += 1;
        }
        else if (strcmp(a, "--dwarfdump") == 0 && value != NULL)
        {
            options.dwarfdump = value;
            i += 1;
        }
        else if (strcmp(a, "--source") == 0 && value != NULL)
        {
            options.source_dir = value;
            i += 1;
        }
        else if (strcmp(a, "--out") == 0 && value != NULL)
        {
            options.out = value;
            i += 1;
        }
        else if (strcmp(a, "--from") == 0 && value != NULL)
        {
            options.from = strtoul(value, NULL, 10);
            i += 1;
        }
        else if (strcmp(a, "--count") == 0 && value != NULL)
        {
            options.count = strtoul(value, NULL, 10);
            i += 1;
        }
        else if (strcmp(a, "--jobs") == 0 && value != NULL)
        {
            options.jobs = atoi(value);
            i += 1;
        }
        else if (strcmp(a, "--timeout") == 0 && value != NULL)
        {
            options.timeout = atoi(value);
            i += 1;
        }
        else if (strcmp(a, "--g") == 0)
        {
            options.debug = 1;
        }
        else if (strcmp(a, "--keep") == 0)
        {
            options.keep = 1;
        }
        else if (strcmp(a, "--pin-offsets") == 0)
        {
            options.pin_offsets = 1;
        }
        else if (strcmp(a, "--ubsan") == 0)
        {
            options.ubsan = 1;
        }
        else
        {
            usage();
        }
    }
    if (options.buster == NULL)
    {
        usage();
    }
    if (options.jobs <= 0)
    {
        const char* cores = getenv("CORES");
        options.jobs = cores != NULL ? atoi(cores) : (int)sysconf(_SC_NPROCESSORS_ONLN);
        if (options.jobs <= 0)
        {
            options.jobs = 1;
        }
    }
    mkdir(options.out, 0755);

    // The generator and lib.o, built once.
    int timed_out = 0;
    char* gen_source = format("%s/gen.c", options.source_dir);
    char* lib_source = format("%s/lib.c", options.source_dir);
    char* gen = format("%s/gen", options.out);
    char* lib = format("%s/lib.o", options.out);
    char* const gen_argv[] = { (char*)options.clang, "-O2", "-o", gen, gen_source, NULL };
    char* const lib_argv[] = { (char*)options.clang, "-O2", "-c", "-o", lib, lib_source, NULL };
    if (!succeeded(run_command(gen_argv, NULL, NULL, NULL, 300, &timed_out)) ||
        !succeeded(run_command(lib_argv, NULL, NULL, NULL, 300, &timed_out)))
    {
        fprintf(stderr, "run: can't build %s or %s with %s\n", gen_source, lib_source, options.clang);
        return 1;
    }

    struct timespec start;
    clock_gettime(CLOCK_MONOTONIC, &start);
    pid_t* workers = calloc((size_t)options.jobs, sizeof(pid_t));
    for (int w = 0; w < options.jobs; w += 1)
    {
        pid_t pid = fork();
        if (pid == 0)
        {
            char* path = format("%s/results.%d.tsv", options.out, w);
            FILE* results = fopen(path, "w");
            if (results == NULL)
            {
                _exit(1);
            }
            for (unsigned long i = (unsigned long)w; i < options.count; i += (unsigned long)options.jobs)
            {
                check_seed(options.from + i, results);
            }
            fclose(results);
            _exit(0);
        }
        workers[w] = pid;
    }
    for (int w = 0; w < options.jobs; w += 1)
    {
        int status = 0;
        waitpid(workers[w], &status, 0);
    }
    struct timespec end;
    clock_gettime(CLOCK_MONOTONIC, &end);

    // Merge the workers' lines in seed order, and count.
    char* merged_path = format("%s/results.tsv", options.out);
    FILE* merged = fopen(merged_path, "w");
    static const char* const statuses[] = { "ok",      "DIFF",  "oracle",     "bail",     "not-tape",
                                             "compile", "dwarf", "clang-fail", "gen-fail", "ub" };
    unsigned long counts[10] = { 0 };
    char** lines = calloc(options.count, sizeof(char*));
    for (int w = 0; w < options.jobs; w += 1)
    {
        char* path = format("%s/results.%d.tsv", options.out, w);
        FILE* file = fopen(path, "r");
        char buffer[8192];
        while (file != NULL && fgets(buffer, sizeof(buffer), file) != NULL)
        {
            unsigned long seed = strtoul(buffer, NULL, 10);
            if (seed >= options.from && seed - options.from < options.count)
            {
                lines[seed - options.from] = strdup(buffer);
            }
        }
        if (file != NULL)
        {
            fclose(file);
        }
        unlink(path);
        free(path);
    }
    for (unsigned long i = 0; i < options.count; i += 1)
    {
        if (lines[i] != NULL)
        {
            fputs(lines[i], merged);
            for (int s = 0; s < 10; s += 1)
            {
                counts[s] += (unsigned long)has_status(lines[i], statuses[s]);
            }
        }
    }
    fclose(merged);
    double seconds = (double)(end.tv_sec - start.tv_sec) + (double)(end.tv_nsec - start.tv_nsec) * 1e-9;
    printf("seeds %lu to %lu, %d jobs, %.1f s%s\n", options.from, options.from + options.count - 1, options.jobs,
           seconds, options.debug ? ", buster with -g" : "");
    for (int s = 0; s < 10; s += 1)
    {
        printf("  %-10s %lu\n", statuses[s], counts[s]);
    }
    for (unsigned long i = 0; i < options.count; i += 1)
    {
        if (lines[i] != NULL && !has_status(lines[i], "ok") && !has_status(lines[i], "bail"))
        {
            printf("  %s", lines[i]);
        }
    }
    return counts[1] + counts[2] + counts[4] + counts[5] + counts[6] + counts[7] + counts[8] + counts[9] != 0 ? 1 : 0;
}
