// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Adapted from startup-00129 at f9debacd24. Check every event against the ordered low-address projection in sites.tsv.
// No access to a compiler image on replay. See build/map.mk for regeneration.
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct Site Site;
struct Site
{
    char address[16];
    char ip[16];
    char section[48];
    char function[160];
    unsigned window;
};

typedef struct Map Map;
struct Map
{
    int used;
    int direct;
    int opt;
    int other;
    int ro;
    int bss;
    Site sites[100];
};

static const char* file;
static char buf[1024];

static void require(bool valid)
{
    if (!valid)
    {
        fprintf(stderr, "invalid diagnostic %s near %.110s\n", file, buf);
        exit(2);
    }
}

static void line(FILE* f)
{
    require(fgets(buf, sizeof(buf), f) && strchr(buf, '\n'));
}

static void read_map(Map* m, FILE* f, int input, const char* arm, int pad)
{
    file = "sites.tsv";
    long pos = ftell(f);
    unsigned window[100];
    while (fgets(buf, sizeof(buf), f))
    {
        int p;
        int n;
        char tag[8];
        int source;
        unsigned a;
        unsigned page;
        unsigned w;
        Site s;
        require(sscanf(buf, "%d.c%7s%d%d%15s%x%x%47s%*s%*s%15s%*s%159s", &source, tag, &p, &n,
                       s.address, &page, &w, s.section, s.ip, s.function) == 10);
        if (input != source || p != pad || strcmp(tag, arm))
        {
            require(!fseek(f, pos, SEEK_SET));
            break;
        }
        pos = ftell(f);
        require(sscanf(s.address, "%x", &a) == 1 && page == (a & ~4095) && w == (a & ~65535));
        require(m->used < 100 && n == m->used + 1);
        if (!strcmp(s.section, ".bss"))
        {
            m->bss += 1;
        }
        else
        {
            for (int i = 0; i < m->used; i += 1)
            {
                require(window[i] != w);
            }
            if (!strcmp(s.section, ".text"))
            {
                m->direct += 1;
            }
            else if (!strcmp(s.section, ".text_opt"))
            {
                m->opt += 1;
            }
            else if (!strncmp(s.section, ".wf_opt_", 8))
            {
                m->other += 1;
            }
            else
            {
                require(!strcmp(s.section, "ELF") || !strcmp(s.section, ".cc_ro") || !strcmp(s.section, ".dormant_ro"));
                m->ro += 1;
            }
        }
        s.window = w;
        window[m->used] = w;
        m->sites[m->used++] = s;
    }
    require(!ferror(f) && m->used > 0);
}

// Compare the ordered window stream for file-backed mappings, retaining
// the exact byte address (including repeated faults) for anonymous BSS.
// Excluding the skip entry must reconcile every other touch between t5 and t6.
static void compare_layout(const Map* old, const Map* relink, unsigned extra)
{
    int next = 0;
    int removed = 0;
    for (int i = 0; i < relink->used; i += 1)
    {
        const Site* a = &relink->sites[i];
        if (extra && a->window == extra)
        {
            require(!strcmp(a->function, "wf_warp_inactive_if") && !strcmp(a->address, a->ip));
            removed += 1;
        }
        else
        {
            require(next < old->used);
            const Site* b = &old->sites[next++];
            require(a->window == b->window && !strcmp(a->section, b->section));
            if (!strcmp(a->section, ".bss"))
            {
                require(!strcmp(a->address, b->address));
            }
        }
    }
    require(next == old->used && removed == (extra != 0));
}

static void verify_image(const char* arm, int pad, const char* list)
{
    const char* manifest = arm[1] == '4' ? "build/frozen.sha256" : arm[1] == '5' ? "build/trial.sha256" : "build/layout.sha256";
    if (!strcmp(arm, "t6p"))
    {
        manifest = "build/private.sha256";
    }
    if (!strcmp(arm, "t7s"))
    {
        manifest = "build/candidate.sha256";
    }
    FILE* hashes = fopen(manifest, "r");
    require(hashes != NULL);
    char path[128];
    snprintf(path, sizeof(path), "%s/p%d/buster-cc", arm, pad);
    char row[256];
    int matches = 0;
    while (fgets(row, sizeof(row), hashes))
    {
        char sha[65];
        char key[128];
        require(sscanf(row, "%64[0-9a-f] %127s", sha, key) == 2 && strlen(sha) == 64);
        if (!strcmp(path, key))
        {
            char expected[256];
            snprintf(expected, sizeof(expected), "# image %s %d %s %s\n", arm, pad, sha, list);
            require(!strcmp(buf, expected));
            matches += 1;
        }
    }
    require(!ferror(hashes) && !fclose(hashes) && matches == 1);
}

static void receipt(FILE* f, int input, const char* digest, int arm, int round, unsigned long long* copies, int* total)
{
    line(f);
    char expected[128];
    snprintf(expected, sizeof(expected), "# round %d a%02dc%02d\n", round, arm, round % 4);
    require(!strcmp(buf, expected));
    line(f);
    int index;
    int major;
    int size;
    require(sscanf(buf, "%d%d%d%d", &index, total, &major, &size) == 4 && index == 1 && major == 0 && size > 0);
    line(f);
    snprintf(expected, sizeof(expected), "/a%02dc%02d ino=", arm, round % 4);
    const char* stack = input == 162 ? "prefix=00 argc=7 stack_ptrs=12 stack_bytes=332 expected_procs=1 list_sha256=" :
                                       "prefix=E2 argc=8 stack_ptrs=12 stack_bytes=341 expected_procs=1 list_sha256=";
    require(strstr(buf, expected) && strstr(buf, stack) && strstr(buf, digest));
    unsigned long long ino;
    require(sscanf(buf, "VERIFY_START bin=%*255s ino=%llu", &ino) == 1 && ino > 0);
    if (round < 4)
    {
        for (int i = 0; i < round; i += 1)
        {
            require(ino != copies[i]);
        }
        copies[round] = ino;
    }
    else
    {
        require(ino == copies[round % 4]);
    }
    line(f);
    require(strstr(buf, "VERIFY_DONE spawned_processes=1 list_sha256=") && strstr(buf, digest));
    line(f);
    int self;
    int child;
    int sum;
    require(sscanf(buf, "RUSAGE self_minflt=%d self_majflt=0 child_minflt=%d child_majflt=0 total_minflt=%d", &self, &child, &sum) == 3);
    require(self >= 0 && child == *total && sum == self + child && strstr(buf, "total_majflt=0 "));
    line(f);
    int pid;
    require(sscanf(buf, "# pid %d", &pid) == 1 && pid > 0);
}

static void analyze(const Map* m, int input, const char* arm, int id, int pad, const char* digest)
{
    char path[128];
    snprintf(path, sizeof(path), "trace/%05d-%s-%d.log", input, arm, pad);
    file = path;
    FILE* f = fopen(path, "r");
    require(f != NULL);
    line(f);
    verify_image(arm, pad, digest);
    unsigned long long copies[4] = { 0 };
    for (int r = 0; r < 8; r += 1)
    {
        int wait;
        receipt(f, input, digest, id, r, copies, &wait);
        int pre = 0;
        int fixed = 0;
        int dynamic = 0;
        int dyn_kernel = 0;
        line(f);
        while (buf[0] != '#')
        {
            char type;
            char a[16];
            char ip[16];
            char extra;
            require(sscanf(buf, "%c %15s %15s %c", &type, a, ip, &extra) == 3);
            if (type == 'P')
            {
                require(!fixed && !dynamic && !strcmp(buf, "P D D\n"));
                pre += 1;
            }
            else
            {
                require(type == 'E');
                if (!strcmp(a, "D"))
                {
                    require(!strcmp(ip, "K") || strspn(ip, "0123456789abcdef") == strlen(ip));
                    dynamic += 1;
                    dyn_kernel += !strcmp(ip, "K");
                }
                else
                {
                    require(fixed < m->used && !strcmp(a, m->sites[fixed].address) && !strcmp(ip, m->sites[fixed].ip));
                    fixed += 1;
                }
            }
            line(f);
        }
        int count;
        require(sscanf(buf, "# events %d", &count) == 1 && fixed == m->used && count == pre + fixed + dynamic);
        int x = m->direct + m->opt + m->other;
        printf("%05d.c\t%s\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\n",
               input, arm, pad, r, wait, count, wait - count, pre, m->direct, m->opt, m->other, x, m->ro, m->bss, dynamic, dyn_kernel);
    }
    require(fgetc(f) == EOF && !ferror(f) && !fclose(f));
}

int main(int argc, char** argv)
{
    file = "sites.tsv";
    require(argc == 3 && strlen(argv[1]) == 64 && strlen(argv[2]) == 64);
    FILE* f = fopen(file, "r");
    require(f != NULL);
    line(f);
    puts("input\tarm\tpad\tround\twait4\tperf\tgap\tpre_exec\ttext\ttext_opt\tother_x\texec\tro\tbss\thigh\thigh_kernel");
    const char* names[] = { "t4p", "t4s", "t5p", "t5s", "t6p", "t6s", "t7s" };
    Map baseline[2][3];
    for (int level = 0; level <= 1; level += 1)
    {
        int input = level ? 129 : 162;
        int pads[] = { level ? 1584 : 0, 3168, 3696 };
        for (int i = level ? 5 : 0; i < 7; i += 1)
        {
            for (int j = 0; j < 3; j += 1)
            {
                Map m = { 0 };
                read_map(&m, f, input, names[i], pads[j]);
                analyze(&m, input, names[i], i, pads[j], argv[level + 1]);
                if (!level && (i == 2 || i == 3))
                {
                    baseline[i - 2][j] = m;
                }
                if (!level && (i == 4 || i == 5))
                {
                    unsigned extra = i == 4 ? 0x6e0000 : 0x6c0000;
                    compare_layout(&baseline[i - 4][j], &m, pads[j] ? extra : 0);
                }
                if (!level && i == 6)
                {
                    // The entire t7s file-backed window stream and every
                    // BSS address must now match t5s at all three pads.
                    compare_layout(&baseline[1][j], &m, 0);
                }
            }
        }
    }
    require(fgetc(f) == EOF && !ferror(f) && !fclose(f));
    require(!fflush(stdout));
    return 0;
}
