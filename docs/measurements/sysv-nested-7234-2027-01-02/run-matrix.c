// From the buster root: run-matrix DIRECTORY [--baseline]
// Build each side of the unchanged #7242 programs independently. Both sides include
// a caller and a callee. Check every case in each direction and both link orders.
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>
#include <string.h>
#include <sys/wait.h>

static const char* const names[] = {
    "a_m4_min", "a_m4_sep", "a_m3_active", "a_dir_m4", "a_ret_m4",
    "b_m7_min", "b_m7_ctx", "b_m6_active", "b_dir_m7", "b_ret_m7",
    "inner_u32_m4", "bf24_m4", "v4_al64_v64", "v4_al64_v64_ret",
    "spill_a", "spill_b", "ctl_al16", "ctl_plain_v16", "ctl_v32_al32",
    "ctl_fld_al32", "ctl_s11_pad", "ctl_v4_v32_plain", "ctl_v4_d16",
    "padonly32_m4"
};

static const char* const driver[] = {
    "clang", "gcc", "build/v3/buster-opt --host-tier=v3",
    "build/vector/buster-opt --host-tier=zen5"
};
static const char* const label[] = { "clang", "gcc", "buster-v3", "buster-vector" };
static const char* const suite[] = { "defects", "controls", "extension" };
static const char* const src = "src/samples/compiler/opt/exec/wide_overaligned_union";
static const char* root;
static bool baseline;
static unsigned total[3], failures[3], bad, linked;

static int run(const char* fmt, ...)
{
    char cmd[4096];
    va_list ap;
    va_start(ap, fmt);
    int len = vsnprintf(cmd, sizeof(cmd), fmt, ap);
    va_end(ap);
    int rc = len > 0 && (size_t)len < sizeof(cmd) ? system(cmd) : -1;
    if (rc < 0 || !WIFEXITED(rc) || WEXITSTATUS(rc) > 1)
    {
        fprintf(stderr, "execution failure %d: %s\n", rc, cmd);
        exit(2);
    }
    return WEXITSTATUS(rc);
}

static void build(unsigned v, unsigned ext)
{
    const unsigned width = v == 3 ? 32 : 64;
    if (run("clang -std=gnu17 -O2 -DWIDE=%u %s -c %s_%s.c -o %s/main.o", width,
            ext ? "-DEXT_MAIN" : "", src, ext ? "ext" : "main", root))
    {
        exit(2);
    }
    for (unsigned cc = 0; cc < 4; ++cc)
    {
        for (unsigned o = 0; o <= 2; o += 2)
        {
            for (unsigned side = 0; side < 2; ++side)
            {
                const char* opt = cc >= 2 && o ? "--opt-report --opt-verify --opt-strict" : "";
                const char a = side ? 'b' : 'a';
                const char b = side ? 'a' : 'b';
                if (run("%s -O%u %s -std=gnu17 -march=x86-64-v%u -DWIDE=%u -DSIDE=%c -DOTHER=%c "
                        "-c %s%s.c -o %s/%s-O%u-%c.o", driver[cc], o, opt, v, width, a, b,
                        src, ext ? "_ext" : "", root, label[cc], o, a))
                {
                    exit(2);
                }
            }
        }
    }
}

static void check(unsigned v, unsigned category, const char* a, const char* b)
{
    const unsigned first = category == 0 ? 0 : category == 1 ? 14 : 23;
    const unsigned count = category == 0 ? (v == 3 ? 12 : 14) : category == 1 ? (v == 3 ? 7 : 9) : 1;
    const int rc = run("%s/check %s%s > %s/observations", root, category == 2 ? "" : "--",
                       category == 2 ? "" : suite[category], root);
    char path[512], line[256];
    snprintf(path, sizeof(path), "%s/observations", root);
    FILE* file = fopen(path, "r");
    bool seen[14][2] = { { false } };
    unsigned rows = 0, failed = 0;
    while (file && fgets(line, sizeof(line), file))
    {
        char status[32] = "", name[64] = "", dir[16] = "", signal[16] = "", extra[16] = "";
        const int fields = sscanf(line, "%31s %63s %15s %15s %15s", status, name, dir, signal, extra);
        const bool pass = fields == 3 && !strcmp(status, "PASS");
        const bool mismatch = fields == 3 && !strcmp(status, "MISMATCH");
        const bool sig = fields == 4 && !strcmp(status, "SIGNAL") && !strcmp(signal, "sig=11");
        unsigned i = 0;
        while (i < count && strcmp(names[first + i], name))
        {
            ++i;
        }
        const unsigned d = !strcmp(dir, "a->b") ? 0 : !strcmp(dir, "b->a") ? 1 : 2;
        if (!strchr(line, '\n') || i >= count || d > 1 || seen[i][d] || !(pass || mismatch || sig))
        {
            fprintf(stderr, "bad record %s %s: %s", a, b, line);
            exit(2);
        }
        seen[i][d] = true;
        ++rows;
        failed += !pass;
        printf("v%u\t%s\t%s\t%s\t%s\t%s\t%s\t%s\n", v, suite[category], a, b,
               d ? b : a, d ? a : b, name, sig ? "SIGSEGV" : status);
    }
    if (!file || ferror(file) || fclose(file) || rows != count * 2 || rc != (failed != 0))
    {
        fprintf(stderr, "incomplete run %s %s, %u rows and status %d\n", a, b, rows, rc);
        exit(2);
    }
    total[category] += rows;
    failures[category] += failed;
    bad += !baseline || category == 1 ? failed : 0;
}

int main(int argc, char** argv)
{
    if ((argc != 2 && !(argc == 3 && !strcmp(argv[2], "--baseline"))) ||
        strlen(argv[1]) > 400 || strspn(argv[1], "/-.0123456789_abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ") != strlen(argv[1]))
    {
        exit(2);
    }
    root = argv[1];
    baseline = argc == 3;
    puts("target\tsuite\tside-a\tside-b\tcaller\tcallee\tcase\toutcome");
    for (unsigned v = 3; v <= 4; ++v)
    {
        for (unsigned ext = 0; ext < 2; ++ext)
        {
            build(v, ext);
            for (unsigned i = 0; i < 32; ++i)
            {
                char dut[48], ref[48];
                snprintf(dut, sizeof(dut), "%s-O%u", label[2 + ((i >> 4) & 1)], (i >> 2) & 2);
                snprintf(ref, sizeof(ref), "%s-O%u", label[(i >> 2) & 1], i & 2);
                const char* a = (i & 1) ? dut : ref;
                const char* b = (i & 1) ? ref : dut;
                if (run("clang -no-pie -fuse-ld=lld %s/%s-a.o %s/%s-b.o %s/main.o -o %s/check", root, a, root, b, root, root))
                {
                    exit(2);
                }
                ++linked;
                if (!ext)
                {
                    check(v, 0, a, b);
                    check(v, 1, a, b);
                }
                else
                {
                    check(v, 2, a, b);
                }
            }
        }
    }
    fprintf(stderr, "%u binaries\n", linked);
    for (unsigned c = 0; c < 3; ++c)
    {
        fprintf(stderr, "%s %u/%u PASS, %u failed\n", suite[c], total[c] - failures[c], total[c], failures[c]);
    }
    return bad || linked != 128 || (baseline && !failures[0]) ? 1 : 0;
}
