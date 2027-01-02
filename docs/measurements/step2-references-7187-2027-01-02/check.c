// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2027 David Gonzalez Martin. See LICENSE and README.md.
// Standalone #7187 fixtures. Only capture emits a new table, to stdout.
// The other commands consume the checked-in table or the separate #7232 case.
#define _POSIX_C_SOURCE 200809L
#include <errno.h>
#include <fcntl.h>
#include <openssl/sha.h>
#include <stdbool.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>

#define BUSTER_COUNT(a) (sizeof(a) / sizeof((a)[0]))
#define BUSTER_TARGETS 65
#define BUSTER_FILL 255
#define BUSTER_ARGS 320
#define BUSTER_FLAGS 512

static char work[] = ".step2-XXXXXX";
static char object[64], facts[64], data[64], errors[64];
static char target[BUSTER_TARGETS][64], definition[BUSTER_FILL][40];
static const char* const reloc[] = { "__PIC__", "__pic__", "__PIE__", "__pie__" };
static const char* context = "setup";
static const char* cc;
static const char* opt;
static const char* subcommand;
static const char* resource;

static _Noreturn void fail(const char* fmt, ...)
{
    fprintf(stderr, "FAIL [%s] ", context);
    va_list ap;
    va_start(ap, fmt);
    vfprintf(stderr, fmt, ap);
    va_end(ap);
    fputc('\n', stderr);
    exit(1);
}

static bool same(const char* a, const char* b)
{
    return strcmp(a, b) == 0;
}

static void format(char* buf, size_t cap, const char* fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    const int n = vsnprintf(buf, cap, fmt, ap);
    va_end(ap);
    if (n < 0 || (size_t)n >= cap)
    {
        fail("buffer exhausted");
    }
}

static FILE* open_file(const char* path, const char* mode)
{
    FILE* f = fopen(path, mode);
    if (!f)
    {
        fail("open %s (%s)", path, strerror(errno));
    }
    return f;
}

static void close_file(FILE* f)
{
    if (ferror(f) || fclose(f))
    {
        fail("file I/O error");
    }
}

static size_t read_file(const char* path, void* buf, size_t cap)
{
    FILE* f = open_file(path, "rb");
    const size_t n = fread(buf, 1, cap, f);
    if (!feof(f) || n == 0)
    {
        fail("empty or oversized %s", path);
    }
    close_file(f);
    return n;
}

static void digest(const char* path, char out[65])
{
    static unsigned char buf[8388608];
    unsigned char sum[32];
    const size_t n = read_file(path, buf, sizeof(buf));
    if (!SHA256(buf, n, sum))
    {
        fail("SHA256 %s", path);
    }
    for (int i = 0; i < 32; i += 1)
    {
        format(out + 2 * i, 3, "%02x", sum[i]);
    }
}

static void cleanup(void)
{
    unlink(object);
    unlink(facts);
    unlink(data);
    unlink(errors);
    rmdir(work);
}

static void absent(const char* path)
{
    if (unlink(path) != 0 && errno != ENOENT)
    {
        fail("unlink %s (%s)", path, strerror(errno));
    }
}

// One pair per macro distinguishes an undefined name from a definition to zero.
// Buster has no -E. Both compilers put the single initialized array in .data.
static void emit_name(FILE* f, const char* name)
{
    fprintf(f, "#ifdef %s\n1, %s,\n#else\n0, 0,\n#endif\n", name, name);
}

static void setup(void)
{
    if (!mkdtemp(work))
    {
        fail("mkdtemp (%s)", strerror(errno));
    }
    format(facts, sizeof(facts), "%s/facts.c", work);
    format(object, sizeof(object), "%s/out.o", work);
    format(data, sizeof(data), "%s/data", work);
    format(errors, sizeof(errors), "%s/errors", work);
    if (atexit(cleanup))
    {
        fail("atexit");
    }
    FILE* list = open_file("targets.txt", "r");
    FILE* f = open_file(facts, "w");
    fputs("int facts[] = {7187,\n", f);
    for (size_t i = 0; i < BUSTER_COUNT(reloc); i += 1)
    {
        emit_name(f, reloc[i]);
    }
    emit_name(f, "__OPTIMIZE__");
    emit_name(f, "__NO_INLINE__");
    for (int i = 0; i < BUSTER_TARGETS; i += 1)
    {
        if (fscanf(list, "%63s", target[i]) != 1 || (i && strcmp(target[i - 1], target[i]) >= 0))
        {
            fail("bad target name list at %d", i);
        }
        emit_name(f, target[i]);
    }
    char extra;
    if (fscanf(list, " %c", &extra) != EOF)
    {
        fail("extra target");
    }
    close_file(list);
    for (int i = 1; i <= BUSTER_FILL; i += 1)
    {
        char name[32];
        format(name, sizeof(name), "BUSTER_D%d", i);
        format(definition[i - 1], sizeof(definition[0]), "-D%s=%d", name, 1000 + i);
        emit_name(f, name);
    }
    fputs("};\n", f);
    close_file(f);
}

static int run(const char** av)
{
    const pid_t child = fork();
    if (child == 0)
    {
        const int fd = open(errors, O_CREAT | O_TRUNC | O_WRONLY, 0600);
        if (fd < 0 || dup2(fd, STDERR_FILENO) < 0 || dup2(fd, STDOUT_FILENO) < 0)
        {
            _exit(126);
        }
        execvp(av[0], (char* const*)av);
        _exit(127);
    }
    int status;
    if (child < 0 || waitpid(child, &status, 0) != child || !WIFEXITED(status) || WEXITSTATUS(status) > 1)
    {
        fail("failed to run %s normally", av[0]);
    }
    return WEXITSTATUS(status);
}

// The case language has whitespace-separated words and one shorthand @N.
// No shell expansion, response files or option sorting.
static void compile(const char* driver, const char* flags, const char* source, const char* refusal)
{
    const char* av[BUSTER_ARGS];
    int n = 0;
    av[n++] = driver;
    if (subcommand)
    {
        av[n++] = subcommand;
    }
    char copy[BUSTER_FLAGS];
    format(copy, sizeof(copy), "%s", flags);
    for (char* a = strtok(copy, " "); a; a = strtok(NULL, " "))
    {
        if (a[0] == '@')
        {
            char* end;
            const long count = strtol(a + 1, &end, 10);
            if (*end || count < 1 || count > BUSTER_FILL || count + n >= BUSTER_ARGS - 10)
            {
                fail("bad definition range %s", a);
            }
            for (int i = 0; i < count; i += 1)
            {
                av[n++] = definition[i];
            }
        }
        else
        {
            if (n >= BUSTER_ARGS - 10)
            {
                fail("too many arguments");
            }
            av[n++] = a;
        }
    }
    av[n++] = "-w";
    av[n++] = "-c";
    if (resource)
    {
        av[n++] = "-isystem";
        av[n++] = resource;
        av[n++] = "-iquote";
        av[n++] = ".";
    }
    av[n++] = source;
    av[n++] = "-o";
    av[n++] = object;
    av[n] = NULL;
    absent(object);
    const int rc = run(av);
    struct stat st;
    const int exists = lstat(object, &st);
    if (refusal || rc || exists || !S_ISREG(st.st_mode) || st.st_size < 64)
    {
        const bool missing = exists < 0 && errno == ENOENT;
        char msg[8192];
        FILE* f = open_file(errors, "r");
        const size_t len = fread(msg, 1, sizeof(msg) - 1, f);
        msg[len] = '\0';
        close_file(f);
        const bool pic = refusal && same(refusal, "PIC");
        const bool named = pic ? strstr(msg, "-fPIC") || strstr(msg, "-fpic") : refusal && strstr(msg, refusal);
        if (rc != 1 || !missing || !strstr(msg, "error:") || !named)
        {
            fail("%s %s -c %s expected %s, got exit %d, object %s\n%s", driver, flags, source,
                 refusal ? refusal : "object", rc, missing ? "absent" : "present", msg);
        }
    }
}

typedef struct Values Values;
struct Values
{
    char quad[5];
    char mask[BUSTER_TARGETS + 1];
};

static Values observe_level(const char* driver, const char* flags, int fillers, bool optimized)
{
    compile(driver, flags, facts, NULL);
    absent(data);
    const char* args[] = { "objcopy", "-O", "binary", "-j", ".data", object, data, NULL };
    int32_t words[1 + 2 * (6 + BUSTER_TARGETS + BUSTER_FILL) + 1];
    if (run(args) || read_file(data, words, sizeof(words)) != sizeof(words) - 4 || words[0] != 7187)
    {
        fail("unexpected facts object from %s", driver);
    }
    Values v = { 0 };
    for (int i = 0; i < 6 + BUSTER_TARGETS + BUSTER_FILL; i += 1)
    {
        const int present = words[1 + 2 * i];
        const int value = words[2 + 2 * i];
        if ((present != 0 && present != 1) || (!present && value))
        {
            fail("bad presence/value at %d", i);
        }
        if (i < 6 + BUSTER_TARGETS)
        {
            if (value < 0 || value > 9)
            {
                fail("unexpected macro value %d", value);
            }
            const char ch = present ? '0' + value : '.';
            if (i < 4)
            {
                v.quad[i] = ch;
            }
            else if (i < 6)
            {
                if (ch != (optimized ? "1." : ".1")[i - 4])
                {
                    fail("wrong optimization macros for %s", flags);
                }
            }
            else
            {
                v.mask[i - 6] = ch;
            }
        }
        else
        {
            const int d = i - 6 - BUSTER_TARGETS + 1;
            if (present != (d <= fillers) || (present && value != 1000 + d))
            {
                fail("BUSTER_D%d expected %s, got presence %d value %d", d, d <= fillers ? "defined" : "absent", present, value);
            }
        }
    }
    return v;
}

static Values observe(const char* driver, const char* flags, int fillers)
{
    return observe_level(driver, flags, fillers, false);
}

// Keep flags in original order. Never interpret an option's operand as a
// second option. The grammar here covers the fixtures, not a general driver.
static const char* const family[] = {
    "-fpic", "-fPIC", "-fpie", "-fPIE",
    "-fno-pic", "-fno-PIC", "-fno-pie", "-fno-PIE",
};
static const char* const defaults[] = {
    "11..", "22..", "1111", "2222", "....", "....", "....", "....", "....",
};
static const char* const synth[] = {
    "",
    " -D__PIC__=1 -D__pic__=1 -D__PIE__=1 -D__pie__=1",
    " -D__PIC__=2 -D__pic__=2 -D__PIE__=2 -D__pie__=2",
};

typedef struct Plan Plan;
struct Plan
{
    bool machine;
    bool pic;
    bool explicit_values;
    int level;
    int defs;
    int fillers;
    char stripped[BUSTER_FLAGS];
    char reference[BUSTER_FLAGS];
};

static Plan plan(const char* flags)
{
    Plan p = { 0 };
    char copy[BUSTER_FLAGS];
    format(copy, sizeof(copy), "%s", flags);
    bool operand = false;
    size_t last = BUSTER_COUNT(family);
    size_t used = 0;
    for (char* a = strtok(copy, " "); a; a = strtok(NULL, " "))
    {
        if (!operand)
        {
            size_t i = 0;
            while (i < BUSTER_COUNT(family) && !same(a, family[i]))
            {
                i += 1;
            }
            if (i < BUSTER_COUNT(family))
            {
                last = i;
                continue;
            }
            p.machine |= strncmp(a, "-m", 2) == 0;
            p.defs += strncmp(a, "-D", 2) == 0;
            if (a[0] == '@')
            {
                p.fillers = atoi(a + 1);
                p.defs += p.fillers;
            }
            operand = same(a, "-I") || same(a, "-U") || same(a, "-D");
        }
        else
        {
            operand = false;
        }
        format(p.stripped + used, sizeof(p.stripped) - used, " %s", a);
        used += strlen(a) + 1;
    }
    if (operand || p.defs > 253)
    {
        fail("bad fixture input");
    }
    p.pic = last < 2;
    p.level = last == 2 ? 1 : last == 3 ? 2 : 0;
    p.explicit_values = p.level && p.defs >= 250;
    format(p.reference, sizeof(p.reference), "-O0%s%s", synth[p.level], p.stripped);
    return p;
}

typedef enum
{
    CAPTURE,
    FROZEN,
    CLANG,
    CANDIDATE,
} Action;

static Action action;
static FILE* table;
static int rows, pic_rows, explicit_rows, opt_rows, cc_rows, differences;
static const char header[] = "input\tuser_D\toracle\treference\tPIC_pic_PIE_pie\ttargets\tobject_sha256\n";

// These five feature implications differ from Clang 23.1.4 in the pinned
// optimizer. Pin both answers. Never extend the exception to a whole row.
static void clang_difference(const char* flags, Values* v, const char* name, char clang_value, char frozen_value)
{
    for (int i = 0; i < BUSTER_TARGETS; i += 1)
    {
        if (same(name, target[i]))
        {
            if (v->mask[i] != clang_value)
            {
                fail("unexpected Clang answer for %s", name);
            }
            fprintf(stderr, "%s %s clang=%c frozen=%c\n", flags, name, clang_value, frozen_value);
            v->mask[i] = frozen_value;
            differences += 1;
            break;
        }
    }
}

static void compare_target(const char* flags, Values v, const char* expected)
{
    if (action == CLANG)
    {
        if (same(flags, "-march=znver5 -mno-sse3"))
        {
            clang_difference(flags, &v, "__SSE4A__", '.', '1');
        }
        if (same(flags, "-march=znver5 -mno-avx2"))
        {
            clang_difference(flags, &v, "__AVXVNNI__", '.', '1');
            clang_difference(flags, &v, "__VAES__", '.', '1');
        }
        if (same(flags, "-march=znver5 -mno-avx512bw"))
        {
            clang_difference(flags, &v, "__AVX512BF16__", '.', '1');
        }
        if (same(flags, "-mavx512bf16"))
        {
            clang_difference(flags, &v, "__AVX512BW__", '1', '.');
        }
        if (same(flags, "-mvaes"))
        {
            clang_difference(flags, &v, "__AVX2__", '1', '.');
        }
    }
    for (int i = 0; i < BUSTER_TARGETS; i += 1)
    {
        if (v.mask[i] != expected[i])
        {
            fail("%s got %c expected %c", target[i], v.mask[i], expected[i]);
        }
    }
}

static void row(const char* flags, const char* quad)
{
    char input[BUSTER_FLAGS], prefix[1536], line[2048], hash[65] = "-";
    format(input, sizeof(input), "-O0%s%s", flags[0] ? " " : "", flags);
    context = input;
    const Plan p = plan(flags);
    const char* oracle;
    if (p.pic)
    {
        oracle = "refuse-PIC";
        pic_rows += 1;
    }
    else if (p.explicit_values)
    {
        oracle = "values";
        explicit_rows += 1;
    }
    else if (p.machine)
    {
        oracle = "buster-opt";
        opt_rows += 1;
    }
    else
    {
        oracle = "buster-cc";
        cc_rows += 1;
    }
    const bool bytes = !p.pic && !p.explicit_values;
    format(prefix, sizeof(prefix), "%s\t%d\t%s\t%s\t%s\t", input, p.defs, oracle, bytes ? p.reference : "-", quad);
    const size_t len = strlen(prefix);
    const char* mask = line + len;
    const char* golden = mask + BUSTER_TARGETS + 1;
    if (action != CAPTURE)
    {
        if (!fgets(line, sizeof(line), table) || strncmp(line, prefix, len) || strlen(mask) != BUSTER_TARGETS + 2 + (bytes ? 64 : 1) ||
            mask[BUSTER_TARGETS] != '\t' || golden[bytes ? 64 : 1] != '\n' || (!bytes && *golden != '-'))
        {
            fail("matrix row %d differs from plan. Expected prefix %s", rows + 1, prefix);
        }
    }
    const char* driver = p.machine ? opt : cc;
    Values v = { 0 };
    if (action == CLANG)
    {
        // Suppress distro PIE defaults and only the documented tune exception.
        char clang_flags[BUSTER_FLAGS];
        format(clang_flags, sizeof(clang_flags), "-fno-pic -U__tune_k8__ %s", input);
        v = observe("clang", clang_flags, p.fillers);
    }
    else if (action == CANDIDATE)
    {
        compile(cc, input, "object.c", p.pic ? "PIC" : NULL);
        if (!p.pic)
        {
            digest(object, hash);
            v = observe(cc, input, p.fillers);
        }
    }
    else if (bytes)
    {
        compile(driver, p.reference, "object.c", NULL);
        digest(object, hash);
        v = observe(driver, p.reference, p.fillers);
    }
    else
    {
        // Neither the refusal nor the no-PIE control supplies PIE answers.
        // Confirm that the same target and user definitions fit on their own.
        char control[BUSTER_FLAGS];
        format(control, sizeof(control), "-O0%s", p.stripped);
        v = observe(driver, control, p.fillers);
        if (p.pic)
        {
            compile(driver, input, "object.c", p.machine ? "buster-opt: error: -fPIC is unsupported at -O0" :
                    "buster-cc: error: unsupported option '-f");
        }
        else if (p.defs == 250 && strstr(flags, "-U__PIE__ @250"))
        {
            // This order frees a slot before the last -D. Keep the explicit
            // oracle even when this particular over-budget simulation fits.
            const Values lucky = observe(driver, p.reference, p.fillers);
            if (!same(lucky.quad, quad))
            {
                fail("early -U did not remove the injected definition");
            }
        }
        else
        {
            compile(driver, p.reference, "object.c", "too many -D definitions (253 at most)");
        }
    }
    if ((bytes || action == CLANG || (action == CANDIDATE && !p.pic)) && !same(v.quad, quad))
    {
        fail("macro values %s, expected %s", v.quad, quad);
    }
    if (action == CAPTURE)
    {
        printf("%s%s\t%s\n", prefix, v.mask, hash);
    }
    else
    {
        if (!(action == CANDIDATE && p.pic))
        {
            compare_target(flags, v, mask);
        }
        if (bytes && action != CLANG && strncmp(golden, hash, 64))
        {
            fail("object %s expected %.64s", hash, golden);
        }
    }
    rows += 1;
    context = "matrix";
}

static void group(const char* profile)
{
    char flags[BUSTER_FLAGS];
    const size_t n = BUSTER_COUNT(family);
    for (size_t first = 0; first <= n; first += 1)
    {
        for (size_t last = 0; last <= n; last += 1)
        {
            if (last == n && first != n)
            {
                continue;
            }
            format(flags, sizeof(flags), "%s%s%s%s%s", profile, *profile && last < n ? " " : "",
                   first < n ? family[first] : "", first < n ? " " : "", last < n ? family[last] : "");
            row(flags, defaults[last]);
        }
    }
}

// Exact fingerprints for the archived build, with a separate behavioral
// replay for rebuilds linked against another system libc. A plain object
// alone cannot distinguish the two drivers at this pin.
static void check_pair(bool pinned)
{
    context = "frozen roles";
    if (pinned)
    {
        char hash[65];
        digest(cc, hash);
        if (!same(hash, "789883817866f55bbf4c5f25b4a45b9d6ee712748def0889279cb77453b5fa14"))
        {
            fail("wrong buster-cc SHA-256 %s", hash);
        }
        digest(opt, hash);
        if (!same(hash, "e3fdc0ead81d30b42dcbcb838e9dd4750f7c2eee6fb03468a50f9b7fd28bdbf5"))
        {
            fail("wrong buster-opt SHA-256 %s", hash);
        }
    }
    compile(cc, "-O0 -mavx2", "object.c", "buster-cc: error: unsupported option '-mavx2'");
    compile(opt, "-O0 -mavx2", "object.c", NULL);
    compile(opt, "-O0 -march=bad", "object.c", "unsupported -march target '-march=bad'");
    compile(opt, "-O0 -m32", "object.c", "unsupported option '-m32'");
    compile(opt, "-O0 -mnot-an-isa", "object.c", "unsupported option '-mnot-an-isa'");
}

static void matrix(void)
{
    context = "matrix";
    if (action == CAPTURE)
    {
        fputs(header, stdout);
    }
    else
    {
        char line[256];
        table = open_file("matrix.tsv", "r");
        if (!fgets(line, sizeof(line), table) || !same(line, header))
        {
            fail("missing matrix header");
        }
    }
    static const char* const profiles[] = {
        "", "-march=x86-64", "-march=x86-64-v2", "-march=x86-64-v3", "-march=x86-64-v4", "-march=znver5",
        "-mavx2", "-mno-avx", "-march=x86-64-v3 -mno-avx2",
    };
    for (size_t i = 0; i < BUSTER_COUNT(profiles); i += 1)
    {
        group(profiles[i]);
    }
    static const char* const isa[] = {
        "sse3", "ssse3", "sse4.1", "sse4.2", "popcnt", "cx16", "crc32", "avx", "avx2", "bmi", "bmi2", "fma",
        "f16c", "lzcnt", "movbe", "avx512f", "avx512bw", "avx512cd", "avx512dq", "avx512vl", "pclmul",
        "vpclmulqdq", "avx512vbmi", "avx512vbmi2", "avx512vnni", "avx512bitalg", "avx512vpopcntdq",
        "avx512ifma", "avx512bf16", "gfni", "aes", "vaes", "adx", "sha",
    };
    char flags[BUSTER_FLAGS];
    for (size_t i = 0; i < BUSTER_COUNT(isa); i += 1)
    {
        if (!same(isa[i], "avx2"))
        {
            format(flags, sizeof(flags), "-m%s", isa[i]);
            row(flags, "....");
        }
        format(flags, sizeof(flags), "-march=znver5 -mno-%s", isa[i]);
        row(flags, "....");
    }
    row("-mtune=znver5", "....");
    row("-m64 -fpie", "1111");
    row("-I -march=x86-64-v3 -I -fPIC", "....");
    row("-I -fPIE -mno-cx16", "....");
    row("-march=x86-64-v4 -march=x86-64-v2 -fpie", "1111");
    row("-march=x86-64-v2 -march=x86-64-v4 -fPIE", "2222");
    row("-mavx2 -mno-avx2 -fPIE", "2222");
    row("-mno-avx2 -mavx2 -fpie", "1111");
    row("-mno-popcnt -march=x86-64-v3", "....");
    row("-march=x86-64-v3 -mno-popcnt", "....");
    row("-march=x86-64-v4 -mno-avx", "....");
    row("-fPIC -mpopcnt -fPIE -fno-pic -fpie", "1111");
    row("-fpie -mno-avx -fPIC -fno-PIE", "....");
    row("-fPIC -fno-pie -fpic", "11..");
    row("-fPIE -fno-pic -fPIE", "2222");

    static const char* const user[] = {
        "-U__PIE__ -fPIE", "22.2",
        "-fpie -U __pie__", "111.",
        "-D__PIE__=7 -fpie", "1171",
        "-fPIE -D __PIE__=7", "2272",
        "-fPIE -U__PIE__ -D__PIE__=7", "2272",
        "-D __PIE__=7 -fPIE -U __PIE__", "22.2",
        "-D__pic__=8 -fPIE -D__pic__=0", "2022",
        "-U__PIC__ -U__pic__ -fpie -U__PIE__ -U__pie__", "....",
        "-D__PIC__=9 -U__pic__ -fPIC -U__PIE__ -D__pie__=3 -fpie", "9..3",
        "-D__PIC__=4 -fPIE -fno-pic -D__PIE__=0", "4.0.",
        "-fPIC -U__pie__ -fno-PIE -D __pie__", "...1",
        "-D__PIE__=7 -U__PIE__ -D__PIE__=0", "..0.",
        "-U__AVX2__ -fpie -D__SSE4_2__=0", "1111",
        "-D__AVX2__=7 -U__SSE4_2__ -fPIE", "2222",
    };
    for (size_t i = 0; i < BUSTER_COUNT(user); i += 2)
    {
        row(user[i], user[i + 1]);
        format(flags, sizeof(flags), "-march=x86-64-v3 %s", user[i]);
        row(flags, user[i + 1]);
    }

    static const char* const boundary[] = { "", "-march=x86-64-v3 ", "-mavx2 " };
    for (size_t i = 0; i < BUSTER_COUNT(boundary); i += 1)
    {
        format(flags, sizeof(flags), "%s-fPIE -U__PIE__ @250", boundary[i]);
        row(flags, "22.2");
        format(flags, sizeof(flags), "%s-fPIE @250 -U__PIE__", boundary[i]);
        row(flags, "22.2");
        format(flags, sizeof(flags), "%s-fPIE @253 -fpic", boundary[i]);
        row(flags, "11..");
        for (int n = 249; n <= 253; n += 1)
        {
            format(flags, sizeof(flags), "%s@%d", boundary[i], n);
            row(flags, "....");
            format(flags, sizeof(flags), "%s-fPIC @%d -fno-pie", boundary[i], n);
            row(flags, "....");
            format(flags, sizeof(flags), "%s-fpie @%d", boundary[i], n);
            row(flags, "1111");
            format(flags, sizeof(flags), "%s@%d -fPIE", boundary[i], n);
            row(flags, "2222");
            format(flags, sizeof(flags), "%s-D__PIE__=7 -fpie @%d -U__pic__", boundary[i], n - 1);
            row(flags, "1.71");
        }
    }
    if (action != CAPTURE)
    {
        if (fgetc(table) != EOF)
        {
            fail("extra matrix data");
        }
        close_file(table);
    }
    if (action == CLANG && differences != 6)
    {
        fail("unexpected Clang difference count");
    }
    fprintf(stderr, "%d rows (%d cc, %d opt, %d explicit, %d final PIC)\n", rows, cc_rows, opt_rows, explicit_rows, pic_rows);
}

// Execute a mistaken recipe on the same input. A refusal must be the named
// refusal. An object comparison must actually produce two valid objects.
static void wrong(const char* label, const char* input, const char* driver, const char* args, const char* reason)
{
    context = label;
    char line[2048];
    FILE* f = open_file("matrix.tsv", "r");
    const size_t n = strlen(input);
    while (fgets(line, sizeof(line), f) && (strncmp(line, input, n) || line[n] != '\t'))
    {
    }
    if (feof(f))
    {
        fail("missing comparison %s", input);
    }
    close_file(f);
    char* fields[7];
    fields[0] = strtok(line, "\t\n");
    for (int i = 1; i < 7; i += 1)
    {
        fields[i] = strtok(NULL, "\t\n");
        if (!fields[i])
        {
            fail("short matrix row");
        }
    }
    char hash[65] = "-";
    const bool mismatch = same(reason, "bytes");
    const bool mask = same(reason, "target only");
    const bool acceptance = same(reason, "accepted PIC");
    const bool equal = same(reason, "route only");
    const bool success = mismatch || mask || acceptance || equal;
    compile(driver, args, "object.c", success ? NULL : reason);
    if (success)
    {
        digest(object, hash);
    }
    if (acceptance)
    {
        if (!same(fields[2], "refuse-PIC"))
        {
            fail("expected a refusal row");
        }
    }
    else if (same(fields[2], "values"))
    {
        if (success || !strstr(reason, "too many -D"))
        {
            fail("expected a capacity failure");
        }
    }
    else if (strlen(fields[6]) != 64 || (success && same(hash, fields[6]) != (mask || equal)))
    {
        fail("unexpected sensitivity to wrong reference");
    }
    if (mask)
    {
        const Values v = observe(driver, args, 0);
        if (same(v.mask, fields[5]) || !same(v.quad, fields[4]))
        {
            fail("target mismatch was not isolated");
        }
    }
    const char* role = driver == cc ? "buster-cc" : "buster-opt";
    if (equal && same(role, fields[2]))
    {
        fail("same driver");
    }
    printf("%s\t%s\t%s %s\t%s\t%s\t%s\n", label, input, role, args, reason, fields[6], hash);
}

static void negatives(void)
{
    puts("mistake\tinput\twrong_reference\tdetected_by\texpected_sha256\twrong_sha256");
    wrong("swap plain pair", "-O0", opt, "-O0", "route only");
    wrong("drop v2", "-O0 -march=x86-64-v2", cc, "-O0 -march=x86-64-v2", "bytes");
    wrong("memory instead of YMM", "-O0 -march=x86-64-v3", cc, "-O0 -march=x86-64-v3", "bytes");
    wrong("YMM instead of ZMM", "-O0 -march=x86-64-v4", opt, "-O0 -march=x86-64-v3", "bytes");
    wrong("replace znver5 by v4", "-O0 -march=znver5", opt, "-O0 -march=x86-64-v4", "target only");
    wrong("send feature to cc", "-O0 -mavx2", cc, "-O0 -mavx2", "unsupported option '-mavx2'");
    wrong("drop standalone feature", "-O0 -mpopcnt", cc, "-O0", "bytes");
    wrong("drop disable", "-O0 -march=x86-64-v4 -mno-avx", opt, "-O0 -march=x86-64-v4", "bytes");
    wrong("ignore PIE", "-O0 -fPIE", cc, "-O0 -fPIE", "bytes");
    wrong("collapse levels", "-O0 -fpie", opt, "-O0 -fpie", "bytes");
    wrong("keep first PIE", "-O0 -fPIE -fpie", opt, "-O0 -fPIE -fpie", "bytes");
    wrong("independent off switches", "-O0 -fPIE -fno-pic", opt, "-O0 -fPIE -fno-pic", "bytes");
    wrong("keep cancelled PIC", "-O0 -fPIC -fno-pie", cc, "-O0 -fPIC -fno-pie", "unsupported option '-fPIC'");
    wrong("strip final PIC", "-O0 -fpie -fPIC", cc, "-O0", "accepted PIC");
    wrong("lose target with PIE", "-O0 -march=x86-64-v3 -fpie", cc,
          "-O0 -D__PIC__=1 -D__pic__=1 -D__PIE__=1 -D__pie__=1 -march=x86-64-v3", "bytes");
    wrong("omit lowercase", "-O0 -fPIE", cc, "-O0 -D__PIC__=2 -D__PIE__=2", "bytes");
    wrong("append after undef", "-O0 -U__PIE__ -fPIE", cc,
          "-O0 -U__PIE__ -D__PIC__=2 -D__pic__=2 -D__PIE__=2 -D__pie__=2", "bytes");
    wrong("append after define", "-O0 -D__PIE__=7 -fpie", cc,
          "-O0 -D__PIE__=7 -D__PIC__=1 -D__pic__=1 -D__PIE__=1 -D__pie__=1", "bytes");
    wrong("treat zero as absent", "-O0 -D__pic__=8 -fPIE -D__pic__=0", cc,
          "-O0 -D__PIC__=2 -D__PIE__=2 -D__pie__=2", "bytes");
    for (int n = 250; n <= 253; n += 1)
    {
        char label[32], input[64], args[128];
        format(label, sizeof(label), "inject at %d", n);
        format(input, sizeof(input), "-O0 -fpie @%d", n);
        format(args, sizeof(args), "-O0%s @%d", synth[1], n);
        wrong(label, input, cc, args, "too many -D definitions (253 at most)");
    }
    context = "controls";
}

// The two revisions reserve different numbers of CLI slots. Count actual
// distinct -D arguments. Check every accepted definition and the first excess.
static void limits(int limit)
{
    printf("limit\tdriver\tinjected_D\tuser_D\texit\tquad_or_diagnostic\n");
    for (int i = 0; i < 2; i += 1)
    {
        const char* driver = i ? opt : cc;
        for (int add = 0; add <= 4; add += 4)
        {
            for (int n = 249; n <= 255; n += 1)
            {
                char args[BUSTER_FLAGS], diagnostic[128];
                format(args, sizeof(args), "-O0%s @%d", add ? synth[2] : "", n);
                context = args;
                const bool overflow = n + add > limit;
                if (overflow)
                {
                    format(diagnostic, sizeof(diagnostic), "too many -D definitions (%d at most), at '-DBUSTER_D%d=%d'",
                           limit, limit + 1 - add, 1000 + limit + 1 - add);
                    compile(driver, args, "object.c", diagnostic);
                }
                else
                {
                    const Values v = observe(driver, args, n);
                    if (!same(v.quad, add ? "2222" : "...."))
                    {
                        fail("wrong macro state at capacity");
                    }
                    format(diagnostic, sizeof(diagnostic), "%s", v.quad);
                }
                printf("%d\t%s\t%d\t%d\t%d\t%s\n", limit, i ? "buster-opt" : "buster-cc", add, n, overflow, diagnostic);
            }
        }
    }
    context = "limits";
}

// #7232 uses the actual search driver for each mode, including the host
// selector. No rewritten PIE flag, --opt-list or cross-level byte oracle.
static void mode(const char* role, const char* driver, const char* source, const char* host, const char* options, const char* expected)
{
    char flags[BUSTER_FLAGS], result[256];
    format(flags, sizeof(flags), "%s%s%s", host, *host ? " " : "", options);
    context = flags;
    const bool refusal = expected[0] == '-';
    if (refusal)
    {
        format(result, sizeof(result), "%s:10: error: %s is incompatible with -O0 fallback emission", source, expected);
        compile(driver, flags, source, result);
        char msg[512];
        const size_t n = read_file(errors, msg, sizeof(msg));
        if (n != strlen(result) + 1 || msg[n - 1] != '\n' || memcmp(msg, result, n - 1))
        {
            fail("unexpected additional diagnostic");
        }
    }
    else
    {
        compile(driver, flags, source, NULL);
        digest(object, result);
        if (!same(expected, result))
        {
            fail("%s %s hash %s expected %s", source, role, result, expected);
        }
    }
    printf("%s\t%s\t%s\t%d\t%s\n", source, role, flags, refusal, result);
    context = "modes";
}

static void modes(const char* build)
{
    const char* direct = "8fbace2eb78ed581c026e48a12f86258ecb130b1af7d3418027d5c94e5e89e5a";
    const char* optimized = "de2c8735ad1c0037587de948b512873724734ffadd69d605926ac850a635595c";
    char hash[65];
    digest("replay.c", hash);
    if (!same(hash, "8aac3aca7cc28fba8e571cd4f8b85626814b2dd280220fbbe05f9b01bce22401"))
    {
        fail("wrong #7232 mutant");
    }
    digest("valid.c", hash);
    if (!same(hash, "92f38a02f7bf63621a80e2f56d9cc77f5962ce0ecec86968c42eddef77512662"))
    {
        fail("wrong original unit");
    }
    puts("source\trole\targuments\texit\tobject_sha256_or_diagnostic");
    for (int i = 0; i < 2; i += 1)
    {
        const char* source = i ? "valid.c" : "replay.c";
        for (int j = 0; j < 2; j += 1)
        {
            char plain[4096], optimizer[4096];
            const char* dir = j ? "v3" : "vector";
            const char* host = j ? "--host-tier=v3" : "--host-tier=zen5";
            format(plain, sizeof(plain), "%s/%s/buster-cc", build, dir);
            format(optimizer, sizeof(optimizer), "%s/%s/buster-opt", build, dir);
            mode("buster-cc", plain, source, host, "-O0 -fPIE", direct);
            mode("buster-opt", optimizer, source, host, "-O2 -fPIE", "-fPIE");
            mode("buster-cc", plain, source, host, "-O0", direct);
            mode("buster-opt", optimizer, source, host, "-O2", optimized);
            mode("buster-opt", optimizer, source, host, "-O2 -fno-pie", optimized);
            mode("buster-opt", optimizer, source, host, "-O2 -fpie", "-fPIE");
            mode("buster-opt", optimizer, source, host, "-O2 -fPIC", "-fPIC");
            // Wrong choices can erase the split in either direction.
            mode("wrong-cc", plain, source, host, "-O2 -fPIE", direct);
            mode("wrong-opt", optimizer, source, host, "-O0 -fPIE", "-fPIE");
            mode("wrong-rewrite", optimizer, source, host, "-O2 -D__PIC__=2 -D__pic__=2 -D__PIE__=2 -D__pie__=2", optimized);
        }
    }
}

// Check future acceptance separately from historical reproduction. Compare
// within each level only. These sources don't read the relocation macros.
static void future_modes(void)
{
    context = "future modes";
    for (int i = 0; i < 2; i += 1)
    {
        const char* source = i ? "valid.c" : "replay.c";
        char direct[65], optimized[65];
        compile(cc, "-O0", source, NULL);
        digest(object, direct);
        compile(cc, "-O2", source, NULL);
        digest(object, optimized);
        if (same(direct, optimized))
        {
            fail("mode control did not distinguish -O0 from -O2 for %s", source);
        }
        mode("candidate", cc, source, "", "-O0 -fPIE", direct);
        mode("candidate", cc, source, "", "-O2 -fPIE", optimized);
        mode("candidate", cc, source, "", "-O0 -fpie", direct);
        mode("candidate", cc, source, "", "-O2 -fpie", optimized);
        compile(cc, "-O0 -fPIC", source, "PIC");
        compile(cc, "-O2 -fPIC", source, "PIC");
    }
    // Neither search unit uses PIE macros. A driver that discards -fPIE
    // only at -O2 would otherwise pass both the split and the O0 matrix.
    const char* const flags[] = { "-O0", "-O0 -fpie", "-O0 -fPIE", "-O2", "-O2 -fpie", "-O2 -fPIE" };
    const char* const quads[] = { "....", "1111", "2222" };
    for (size_t i = 0; i < BUSTER_COUNT(flags); i += 1)
    {
        context = flags[i];
        const Values v = observe_level(cc, flags[i], 0, i >= 3);
        if (!same(v.quad, quads[i % 3]))
        {
            fail("mode macro values %s, expected %s", v.quad, quads[i % 3]);
        }
    }
}

// Native is always paired on this CPU. A checked-in CPU mask would silently
// turn the recording machine into the specification for other hosts.
static void native(const char* frozen, const char* candidate, const char* command)
{
    const char* const cases[] = {
        "-march=native",
        "-march=native -fpie",
        "-fpic -march=native -fPIE",
        "-march=native -fPIE -fno-pic",
        "-mno-avx -march=native -fpie -U__pie__",
    };
    const char* const quads[] = { "....", "1111", "2222", "....", "111." };
    puts("input\treference\tPIC_pic_PIE_pie\ttargets\tobject_sha256");
    for (size_t i = 0; i < BUSTER_COUNT(cases); i += 1)
    {
        context = cases[i];
        const Plan p = plan(cases[i]);
        const Values v = observe(frozen, p.reference, 0);
        if (!p.machine || !same(v.quad, quads[i]))
        {
            fail("wrong native plan");
        }
        char hash[65];
        compile(frozen, p.reference, "object.c", NULL);
        digest(object, hash);
        if (candidate)
        {
            char args[BUSTER_FLAGS], result[65];
            format(args, sizeof(args), "-O0 %s", cases[i]);
            subcommand = command;
            const Values actual = observe(candidate, args, 0);
            compile(candidate, args, "object.c", NULL);
            digest(object, result);
            subcommand = NULL;
            if (!same(hash, result) || !same(v.quad, actual.quad) || !same(v.mask, actual.mask))
            {
                fail("native differs from frozen optimizer");
            }
        }
        printf("-O0 %s\t%s\t%s\t%s\t%s\n", cases[i], p.reference, v.quad, v.mask, hash);
    }
}

int main(int argc, char** argv)
{
    setup();
    if (argc >= 3 && argc <= 5 && same(argv[1], "native") && (argc < 5 || same(argv[4], "cc")))
    {
        native(argv[2], argc >= 4 ? argv[3] : NULL, argc == 5 ? argv[4] : NULL);
    }
    else if (argc == 2 && same(argv[1], "clang"))
    {
        action = CLANG;
        matrix();
    }
    else if (argc == 4 && same(argv[1], "modes"))
    {
        resource = argv[3];
        modes(argv[2]);
    }
    else if (argc >= 3 && (same(argv[1], "candidate") || same(argv[1], "future-modes")))
    {
        const bool future = same(argv[1], "future-modes");
        const int required = future ? 4 : 3;
        if (argc == required + 1 && same(argv[required], "cc"))
        {
            subcommand = "cc";
        }
        else if (argc != required)
        {
            fail("expected driver, include directory for future-modes, then optional cc");
        }
        action = CANDIDATE;
        cc = argv[2];
        if (future)
        {
            resource = argv[3];
            future_modes();
        }
        else
        {
            matrix();
        }
    }
    else if (argc == 4)
    {
        cc = argv[2];
        opt = argv[3];
        if (same(argv[1], "capture") || same(argv[1], "frozen") || same(argv[1], "rebuilt"))
        {
            check_pair(!same(argv[1], "rebuilt"));
            action = same(argv[1], "capture") ? CAPTURE : FROZEN;
            matrix();
        }
        else if (same(argv[1], "wrong"))
        {
            check_pair(false);
            negatives();
        }
        else if (same(argv[1], "limits253") || same(argv[1], "limits254"))
        {
            limits(same(argv[1], "limits253") ? 253 : 254);
        }
        else
        {
            fail("unknown command %s", argv[1]);
        }
    }
    else
    {
        fail("see README.md for clang, frozen, rebuilt, native, wrong, limits253, limits254, modes, candidate and future-modes");
    }
    if (fflush(stdout) || ferror(stdout))
    {
        fail("output error");
    }
    return 0;
}
