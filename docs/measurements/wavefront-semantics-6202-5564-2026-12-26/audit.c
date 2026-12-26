// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// One C17 translation unit per test. Run only the hand-reviewed "run" rows.
// From buster's root: build/audit cases.tsv CC OPT CLANG GCC [ID] > results.tsv
#define _POSIX_C_SOURCE 200809L
#include <errno.h>
#include <fcntl.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/resource.h>
#include <sys/wait.h>
#include <unistd.h>

typedef struct Driver Driver;
struct Driver
{
    const char* name;
    const char* path;
    const char* level;
    const char* extra;
    bool reference;
    bool run_only;
};

typedef struct Probe Probe;
struct Probe
{
    char* family;
    char* id;
    char* clause;
    char* kind;
    char* code;
    char* mate;
};

typedef struct Paths Paths;
struct Paths
{
    char src[96];
    char obj[96];
    char dep[96];
    char exe[96];
    char log[96];
};

static void require(bool ok, const char* what)
{
    if (!ok)
    {
        fprintf(stderr, "audit: %s (%s)\n", what, strerror(errno));
        exit(2);
    }
}

static void put_line(const char* path, const char* text)
{
    FILE* f = fopen(path, "w");
    require(f != NULL && fprintf(f, "%s\n", text) > 0 && fclose(f) == 0, path);
}

static int launch(const char* const* args, const char* log)
{
    pid_t pid = fork();
    require(pid >= 0, "fork");
    if (pid == 0)
    {
        int fd = open(log, O_CREAT | O_WRONLY | O_TRUNC, 0600);
        if (fd < 0 || dup2(fd, STDOUT_FILENO) < 0 || dup2(fd, STDERR_FILENO) < 0)
        {
            _exit(127);
        }
        close(fd);
        alarm(10);
        execvp(args[0], (char* const*)args);
        _exit(127);
    }
    int status = 0;
    pid_t child;
    do
    {
        child = waitpid(pid, &status, 0);
    }
    while (child < 0 && errno == EINTR);
    require(child == pid, "waitpid");
    return WIFSIGNALED(status) ? -WTERMSIG(status) : WEXITSTATUS(status);
}

// Distinguish stale products, empty files, valid headers and junk.
static const char* output(const char* path, const char* magic)
{
    const char* result = "absent";
    FILE* f = fopen(path, "rb");
    if (f != NULL)
    {
        char buf[192] = { 0 };
        const size_t n = fread(buf, 1, sizeof(buf) - 1, f);
        require(!ferror(f) && fclose(f) == 0, path);
        if (n == 0)
        {
            result = "empty";
        }
        else if (strcmp(buf, "STALE\n") == 0)
        {
            result = "stale";
        }
        else
        {
            result = strncmp(buf, magic, strlen(magic)) == 0 ? "fresh" : "other";
        }
    }
    else
    {
        require(errno == ENOENT, path);
    }
    return result;
}

// Keep the first line of the first error, else the first warning, else the first line.
static void log_line(char* msg, size_t size, const char* log, const char* dir)
{
    FILE* f = fopen(log, "r");
    require(f != NULL, log);
    char line[2048];
    int best = 0;
    msg[0] = 0;
    while (fgets(line, sizeof(line), f) != NULL && best < 3)
    {
        const int weight = strstr(line, "error:") != NULL ? 3 : strstr(line, "warning:") != NULL ? 2 : 1;
        if (weight > best)
        {
            best = weight;
            line[strcspn(line, "\r\n")] = 0;
            for (char* at = line; *at != 0; ++at)
            {
                if (*at == '\t')
                {
                    *at = ' ';
                }
                if (strncmp(at, dir, strlen(dir)) == 0 && at[strlen(dir)] == '/')
                {
                    memmove(at, at + strlen(dir) + 1, strlen(at + strlen(dir) + 1) + 1);
                    if (*at == 0)
                    {
                        break;
                    }
                }
            }
            snprintf(msg, size, "%.*s", (int)size - 1, line);
        }
    }
    require(!ferror(f) && fclose(f) == 0, log);
}

static void check(const Probe* t, const Driver* d, const Paths* p, const char* dir, bool mate, const char* linker)
{
    const bool run = strcmp(t->kind, "run") == 0;
    const bool sanitize = strcmp(d->name, "ubsan") == 0;
    const bool gnu = strncmp(d->name, "gnu-", 4) == 0;
    const char* args[24] = { d->path, gnu ? "-std=gnu17" : "-std=c17", d->level, "-c", p->src, "-o", p->obj, "-MD", "-MF", p->dep };
    unsigned n = 10;
    if (d->reference)
    {
        args[n++] = "-pedantic-errors";
        // Old-style declarations are obsolescent, but remain valid in C17.
        if (strcmp(d->path, linker) == 0)
        {
            args[n++] = "-Wno-error=strict-prototypes";
            args[n++] = "-Wno-error=deprecated-non-prototype";
        }
    }
    if (d->extra != NULL)
    {
        args[n++] = d->extra;
    }
    if (sanitize)
    {
        args[n++] = "-fno-sanitize-recover=all";
    }
    put_line(p->obj, "STALE");
    put_line(p->dep, "STALE");
    const int rc = launch(args, p->log);
    require(rc != 127, d->path);
    const char* obj = output(p->obj, "\177ELF");
    const char* dep = output(p->dep, p->obj);
    char msg[512];
    log_line(msg, sizeof(msg), p->log, dir);
    const bool diagnostic = strstr(msg, "error:") != NULL || strstr(msg, "warning:") != NULL;
    const char* verdict = "silent";
    if (rc < 0)
    {
        verdict = "signal";
    }
    else if (rc != 0)
    {
        verdict = strstr(msg, "--opt-strict:") != NULL ? "fallback" : diagnostic ? "diagnosed" : "failure";
    }
    else if (strcmp(obj, "fresh") != 0 || strcmp(dep, "fresh") != 0)
    {
        verdict = "output";
    }
    else if (msg[0] != 0)
    {
        verdict = diagnostic ? "warning" : "message";
    }

    char execution[40] = "-";
    if (run && rc == 0 && strcmp(obj, "fresh") == 0)
    {
        const char* cmd[] = { linker, "-no-pie", p->obj, "-o", p->exe, "-lm", sanitize ? "-fsanitize=undefined" : NULL, NULL };
        const int linked = launch(cmd, p->log);
        if (linked != 0)
        {
            verdict = "link";
            log_line(msg, sizeof(msg), p->log, dir);
        }
        else
        {
            const char* program[] = { p->exe, NULL };
            const int a = launch(program, p->log);
            char detail[512];
            log_line(detail, sizeof(detail), p->log, dir);
            const int b = launch(program, p->log);
            snprintf(execution, sizeof(execution), "%d,%d", a, b);
            verdict = a != b ? "unstable" : a < 0 ? "run-signal" : a == atoi(t->mate) ? "right" : "wrong";
            if (strcmp(dep, "fresh") != 0)
            {
                verdict = "output";
            }
            if (detail[0] != 0)
            {
                snprintf(msg, sizeof(msg), "%s", detail);
                verdict = "runtime-message";
            }
        }
    }
    printf("%s\t%s\t%s\t%s\t%s\t%d\t%s\t%s\t%s\t%s\t%s\n",
           t->family, t->id, t->clause, mate ? "control" : t->kind, d->name, rc, obj, dep, execution, verdict,
           msg[0] == 0 ? "-" : msg);
}

static void probe(Probe* t, const Driver* drivers, unsigned count, const char* dir, const char* linker)
{
    Paths p;
    snprintf(p.src, sizeof(p.src), "%s/u.c", dir);
    snprintf(p.obj, sizeof(p.obj), "%s/u.o", dir);
    snprintf(p.dep, sizeof(p.dep), "%s/u.d", dir);
    snprintf(p.exe, sizeof(p.exe), "%s/app", dir);
    snprintf(p.log, sizeof(p.log), "%s/log", dir);
    bool run = strcmp(t->kind, "run") == 0;
    for (unsigned side = 0; side < (run ? 1u : 2u); ++side)
    {
        put_line(p.src, side ? t->mate : t->code);
        for (unsigned i = 0; i < count; ++i)
        {
            const char* name = drivers[i].name;
            const bool extra = strncmp(name, "gnu-", 4) == 0 || strncmp(name, "ped-", 4) == 0;
            if (extra ? !run : run || !drivers[i].run_only)
            {
                check(t, &drivers[i], &p, dir, side != 0, linker);
            }
        }
    }
    fflush(stdout);
    unlink(p.src);
    unlink(p.obj);
    unlink(p.dep);
    unlink(p.exe);
    unlink(p.log);
}

int main(int argc, char** argv)
{
    require(argc == 6 || argc == 7, "usage: audit cases.tsv CC OPT CLANG GCC [ID]");
    const struct rlimit zero = { 0, 0 };
    require(setrlimit(RLIMIT_CORE, &zero) == 0, "disable core dumps");
    const Driver drivers[] = {
        { "clang", argv[4], "-O0", NULL, true, false },
        { "gcc", argv[5], "-O0", NULL, true, false },
        { "clang2", argv[4], "-O2", NULL, true, true },
        { "gcc2", argv[5], "-O2", NULL, true, true },
        { "ubsan", argv[4], "-O1", "-fsanitize=undefined", true, true },
        { "cc", argv[2], "-O0", NULL, false, false },
        { "opt", argv[3], "-O2", NULL, false, false },
        { "verify", argv[3], "-O2", "--opt-verify", false, false },
        { "strict", argv[3], "-O2", "--opt-strict", false, false },
        { "o1", argv[3], "-O1", NULL, false, true },
        { "o3", argv[3], "-O3", NULL, false, true },
        { "gnu-clang", argv[4], "-O0", NULL, false, false },
        { "gnu-gcc", argv[5], "-O0", NULL, false, false },
        { "gnu-cc", argv[2], "-O0", NULL, false, false },
        { "gnu-opt", argv[3], "-O2", NULL, false, false },
        { "ped-cc", argv[2], "-O0", "-pedantic", false, false },
        { "ped-opt", argv[3], "-O2", "-pedantic", false, false },
    };
    FILE* f = fopen(argv[1], "r");
    require(f != NULL, argv[1]);
    char dir[] = "build/sem-XXXXXX";
    require(mkdtemp(dir) != NULL, dir);
    char line[16384];
    unsigned rows = 0;
    puts("family\tid\tclause\tkind\tdriver\trc\tobject\tdepfile\texits\tresult\tmessage");
    while (fgets(line, sizeof(line), f) != NULL)
    {
        if (line[0] == '#' || line[0] == '\n')
        {
            continue;
        }
        require(strchr(line, '\n') != NULL, "row too long or missing final newline");
        line[strcspn(line, "\r\n")] = 0;
        char* fields[6];
        char* next = NULL;
        char* value = strtok_r(line, "\t", &next);
        for (unsigned i = 0; i < 6; ++i)
        {
            require(value != NULL, "missing field");
            fields[i] = value;
            value = strtok_r(NULL, "\t", &next);
        }
        require(value == NULL, "extra field");
        Probe t = { fields[0], fields[1], fields[2], fields[3], fields[4], fields[5] };
        if (strcmp(t.kind, "run") == 0)
        {
            require(strlen(t.mate) <= 3 && strspn(t.mate, "0123456789") == strlen(t.mate) &&
                        atoi(t.mate) <= 255, "bad exit code");
        }
        else
        {
            require(strcmp(t.kind, "constraint") == 0 || strcmp(t.kind, "warn") == 0 ||
                        strcmp(t.kind, "policy") == 0 || strcmp(t.kind, "extension") == 0, "bad case kind");
        }
        if (argc == 6 || strcmp(t.id, argv[6]) == 0)
        {
            probe(&t, drivers, sizeof(drivers) / sizeof(*drivers), dir, argv[4]);
            ++rows;
        }
    }
    require(rows != 0 && !ferror(f) && fclose(f) == 0 && rmdir(dir) == 0, "input or cleanup");
    return 0;
}
