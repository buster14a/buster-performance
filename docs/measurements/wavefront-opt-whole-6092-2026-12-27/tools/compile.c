// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Reproduce one program build at a time. "measure" runs each process under
// the same watch as kit/whole, after the corresponding untimed output check.
// Each object has its own process. FTLC's -c retains the sources, so only
// the complete static build is comparable for that driver.
#define _POSIX_C_SOURCE 200809L
#include <errno.h>
#include <limits.h>
#include <stdbool.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>

enum
{
    MAX_UNITS = 40,
    MAX_ARGS = 96,
    MAX_ARMS = 10,
    LINE_BYTES = 2048,
};

static const char* const sqlite[] = {
    "sqlite3", "speedtest1", NULL,
};
static const char* const lua[] = {
    "lapi", "lauxlib", "lbaselib", "lcode", "lcorolib", "lctype", "ldblib", "ldebug",
    "ldo", "ldump", "lfunc", "lgc", "linit", "liolib", "llex", "lmathlib", "lmem", "loadlib",
    "lobject", "lopcodes", "loslib", "lparser", "lstate", "lstring", "lstrlib", "ltable",
    "ltablib", "ltm", "lua", "lundump", "lutf8lib", "lvm", "lzio", NULL,
};
static const char* const bzip[] = {
    "blocksort", "huffman", "crctable", "randtable", "compress", "decompress", "bzlib", "bzip2", NULL,
};
static const char* const zlib[] = {
    "adler32", "compress", "crc32", "deflate", "gzclose", "gzlib", "gzread", "gzwrite", "infback",
    "inffast", "inflate", "inftrees", "trees", "uncompr", "zutil", "test/minigzip", NULL,
};
static const char* const rad[] = { "../src/radbin/radbin_main", NULL };
static const char* const link_units[] = { "../src/linker/lnk", NULL };

typedef struct Program
{
    const char* name;
    const char* dir;
    const char* prefix;
    const char* const* units;
} Program;

static const Program programs[] = {
    { "st", "inputs/corpus/sqlite/", "", sqlite },
    { "lua", "inputs/lua/src/", "lua_", lua },
    { "bz", "bzip2-1.0.8/", "bz_", bzip },
    { "zl", "zlib-1.3.1/", "zl_", zlib },
    { "rad", "", "", rad },
    { "link", "", "", link_units },
};

static char home[PATH_MAX];
static char strings[512 * 1024];
static size_t used;
static char* words[MAX_ARGS + 1];
static int count;
static const Program* program;
static const char* arm;
static const char* mode;
static const char* kind;
static const char* root;
static const char* dir;
static const char* result;
static const char* tool;
static const char* target;
static bool is_static;
static bool is_rad;
static bool ftlc;
static bool cc;
static bool opt;
static bool gcc;
static int round_id;

static void check(bool valid, const char* msg)
{
    if (!valid)
    {
        fprintf(stderr, "compile: %s\n", msg);
        exit(1);
    }
}

static bool eq(const char* x, const char* y)
{
    return strcmp(x, y) == 0;
}

static char* format(const char* fmt, ...)
{
    char* const s = strings + used;
    va_list ap;
    va_start(ap, fmt);
    const int n = vsnprintf(s, sizeof(strings) - used, fmt, ap);
    va_end(ap);
    check(n >= 0 && (size_t)n < sizeof(strings) - used, "path space");
    used += (size_t)n + 1;
    return s;
}

static void arg(const char* word)
{
    check(count < MAX_ARGS, "argument limit");
    words[count++] = (char*)word;
}

static void begin(const char* bin)
{
    count = 0;
    if (eq(mode, "measure"))
    {
        arg(format("%s/watch", home));
        arg(result);
    }
    arg(bin);
}

static void step(const char* unit)
{
    words[count] = NULL;
    if (eq(mode, "list"))
    {
        printf("%s\t%s\t%s\t%s\t%s", kind, program->name, arm, unit, is_rad ? "inputs/raddebugger/build" : ".");
        for (int i = 0; i < count; ++i)
        {
            printf("\t%s", words[i]);
        }
        putchar('\n');
    }
    else
    {
        if (eq(mode, "measure"))
        {
            check(unlink(result) == 0 || errno == ENOENT, "old counters");
        }
        const pid_t child = fork();
        check(child >= 0, "fork");
        if (child == 0)
        {
            execv(words[0], words);
            perror(words[0]);
            _exit(127);
        }
        int status = 0;
        pid_t done;
        do
        {
            done = waitpid(child, &status, 0);
        } while (done < 0 && errno == EINTR);
        if (done != child || !WIFEXITED(status) || WEXITSTATUS(status) != 0)
        {
            fprintf(stderr, "failed %s %s %s status=%d\n", program->name, arm, unit, status);
            exit(1);
        }
        if (eq(mode, "measure"))
        {
            char line[LINE_BYTES];
            FILE* const file = fopen(result, "r");
            check(file && fgets(line, sizeof(line), file) && strchr(line, '\n') &&
                  getc(file) == EOF && !ferror(file) && fclose(file) == 0, "missing or truncated counter record");
            check(printf("%s\t%s\t%s\t%d\t%s\t%s", kind, program->name, arm, round_id, unit, line) > 0 &&
                  fflush(stdout) == 0, "counter output");
        }
    }
}

static void paths(bool linker)
{
    if (linker || (!cc && !opt))
    {
        arg(format("--sysroot=%s", root));
        arg(format("-B%s/usr/bin/", root));
        if (linker || !gcc)
        {
            arg(format("--gcc-install-dir=%s/usr/lib/gcc/x86_64-linux-gnu/14", root));
        }
    }
    if (!linker)
    {
        arg("-nostdinc");
        arg("-isystem");
        arg(gcc ? format("%s/usr/lib/gcc/x86_64-linux-gnu/14/include", root) :
                  format("%s/usr/lib/clang/23/include", root));
        arg("-isystem");
        arg(format("%s/usr/include/x86_64-linux-gnu", root));
        arg("-isystem");
        arg(format("%s/usr/include", root));
    }
}

static void options(void)
{
    begin(tool);
    if (ftlc)
    {
        arg("-j1");
    }
    if (opt)
    {
        arg("--opt-strict");
    }
    const char level = arm[strlen(arm) - 1];
    arg(cc || level == '0' ? "-O0" : level == '3' ? "-O3" : "-O2");
    arg(target);
    if (!cc)
    {
        arg("-ffp-contract=off");
    }
    arg("-std=gnu17");
    arg("-w");
    if (!ftlc)
    {
        arg("-fno-pie");
        arg("-c");
    }
    if (program->units == sqlite)
    {
        arg("-DSQLITE_THREADSAFE=0");
        arg("-DSQLITE_OMIT_LOAD_EXTENSION");
        arg("-Iinputs/corpus/sqlite");
    }
    else if (program->units == lua)
    {
        arg("-DLUA_COMPAT_5_3");
        arg("-DLUA_USE_POSIX");
        arg("-Dluai_makeseed(L)=0x5eedu");
    }
    else if (program->units == bzip)
    {
        arg("-D_FILE_OFFSET_BITS=64");
    }
    else if (program->units == zlib)
    {
        arg("-Izlib-1.3.1");
        arg("-DHAVE_UNISTD_H");
    }
    else
    {
        arg("-fno-strict-aliasing");
        arg("-mcx16");
        arg("-DBUILD_DEBUG=1");
        arg("-D_GNU_SOURCE");
        arg("-D_USE_MATH_DEFINES");
        arg("-Dstrdup=_strdup");
        arg("-Dgnu_printf=printf");
        arg("-DLNX_WM_ICON=1");
        arg("-DBUILD_GIT_HASH=\"5b0d5f6\"");
        arg("-DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103");
        arg("-I../src");
        arg("-I../local");
        arg(format("-I%s/apt/root/usr/include/freetype2", home));
        arg(format("-I%s/apt/root/usr/include/libpng16", home));
        arg("-isystem");
        arg(format("%s/apt/root/usr/include", home));
    }
    if (!ftlc)
    {
        paths(false);
    }
}

static void make(const char* path)
{
    check(mkdir(path, 0700) == 0 || errno == EEXIST, "create output directory");
}

// The same source order for each compiler. Two orders for two translation
// units, three for the other programs. A permutation visits every unit once.
static int index_of(int i, int n, int order)
{
    int j = i;
    if (order == 1)
    {
        j = n - 1 - i;
    }
    else if (order == 2)
    {
        j = (i * (n == 33 ? 10 : 3) + 5) % n;
    }
    return j;
}

static void build(int order)
{
    used = 0;
    root = format("%s/kitroot", home);
    dir = format("%s/out/%s", home, kind);
    result = format("%s/stats", dir);
    cc = eq(arm, "o0");
    opt = eq(arm, "main");
    ftlc = eq(arm, "f0") || eq(arm, "f3");
    gcc = eq(arm, "gcc2") || eq(arm, "gcc3");
    check(cc || opt || gcc || eq(arm, "clang2") || eq(arm, "clang3") || (ftlc && is_static), "bad arm");
    if (cc || opt)
    {
        tool = format("%s/base-bin/buster-%s", home, cc ? "cc" : "opt");
    }
    else
    {
        tool = ftlc ? format("%s/ftlc", home) : format("%s/usr/bin/%s", root, gcc ? "gcc-14" : "clang");
    }
    if (!eq(mode, "list"))
    {
        make(format("%s/out", home));
        make(dir);
        make(format("%s/obj", dir));
        make(format("%s/obj/%s", dir, arm));
        make(format("%s/bin", dir));
    }
    const char* sources[MAX_UNITS];
    const char* objects[MAX_UNITS];
    int n = 0;
    while (program->units[n])
    {
        check(n < MAX_UNITS, "too many units");
        const char* const name = program->units[n];
        const char* const base = strrchr(name, '/');
        const char* const short_name = is_rad ? program->name : (base ? base + 1 : name);
        sources[n] = format("%s%s.c", program->units == sqlite && n == 1 ? "" : program->dir, name);
        objects[n] = format("%s/obj/%s/%s%s.o", dir, arm, program->prefix, short_name);
        if (!ftlc && order == 0)
        {
            options();
            arg(sources[n]);
            arg("-o");
            arg(objects[n]);
            step(short_name);
        }
        ++n;
    }
    if (is_static)
    {
        if (ftlc)
        {
            options();
        }
        else
        {
            begin(format("%s/usr/bin/clang", root));
            paths(true);
            arg("-static");
        }
        bool visited[MAX_UNITS] = { false };
        for (int i = 0; i < n; ++i)
        {
            const int j = index_of(i, n, order);
            check(!visited[j], "incomplete permutation");
            visited[j] = true;
            arg(ftlc ? sources[j] : objects[j]);
        }
        if (!ftlc)
        {
            arg("-lm");
        }
        arg("-o");
        arg(format("%s/bin/%s.%s.%d", dir, arm, program->name, order));
        step(ftlc ? "@all" : "@link");
    }
}

static int number(const char* str)
{
    char* end = NULL;
    const long value = strtol(str, &end, 10);
    check(end != str && *end == 0 && value >= 0 && value < 1000, "rounds");
    return (int)value;
}

int main(int argc, char** argv)
{
    check(argc >= 7 && argc <= 6 + MAX_ARMS,
          "compile list|build|measure objects|static PROGRAM START COUNT ARM...");
    check(getcwd(home, sizeof(home)) != NULL, "cwd");
    mode = argv[1];
    kind = argv[2];
    is_static = eq(kind, "static");
    check(is_static || eq(kind, "objects"), "kind");
    check(eq(mode, "build") || eq(mode, "measure") || eq(mode, "list"), "mode");
    for (size_t i = 0; i < sizeof(programs) / sizeof(*programs); ++i)
    {
        if (eq(programs[i].name, argv[3]))
        {
            program = &programs[i];
        }
    }
    check(program != NULL, "program");
    is_rad = program->units == rad || program->units == link_units;
    check(!(is_static && is_rad), "no static RAD");
    target = is_static || is_rad ? "-march=x86-64" : "-march=x86-64-v3";
    const int first = number(argv[4]);
    const int rounds = number(argv[5]);
    const bool measure = eq(mode, "measure");
    const int orders = !is_static ? 1 : program->units == sqlite ? 2 : 3;
    check(rounds > 0 && (measure || first + rounds <= orders), "bad count or order");
    const int arms = argc - 6;
    for (int i = 0; i < arms; ++i)
    {
        for (int j = 0; j < i; ++j)
        {
            check(!eq(argv[6 + i], argv[6 + j]), "duplicate arm");
        }
    }
    if (is_rad)
    {
        check(chdir("inputs/raddebugger/build") == 0, "RAD build directory");
    }
    check(setenv("FTLC_NOCACHE", "1", 1) == 0, "disable cache");
    for (round_id = first; round_id < first + rounds; ++round_id)
    {
        for (int i = 0; i < arms; ++i)
        {
            const int idx = measure ? (round_id / 2 + (round_id % 2 ? arms - 1 - i : i)) % arms : i;
            arm = argv[6 + idx];
            build(measure ? 0 : round_id);
        }
    }
    return ferror(stdout) ? 1 : 0;
}
