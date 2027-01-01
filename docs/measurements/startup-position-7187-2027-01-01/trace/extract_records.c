// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Extract compact, attributed TSV records from raw benchpress
// perf script / wait4 trace blocks for Buster #7187 matched F/B/L position study.
#define _POSIX_C_SOURCE 200809L
#include <ctype.h>
#include <errno.h>
#include <inttypes.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_SECS 64
#define MAX_SYMS 16384
#define MAX_VMAS 256
#define MAX_CHILDREN 64
#define MAX_LINE 4096
#define MAX_PATH_LEN 512

typedef struct ElfSec ElfSec;
struct ElfSec
{
    char name[48];
    uint64_t vaddr;
    uint64_t file_off;
    uint64_t size;
    char flags[16];
};

typedef struct ElfSym ElfSym;
struct ElfSym
{
    uint64_t addr;
    uint64_t size;
    char type;
    char name[160];
};

typedef struct ElfImage ElfImage;
struct ElfImage
{
    int pad;
    int nsec;
    int nsym;
    ElfSec secs[MAX_SECS];
    ElfSym syms[MAX_SYMS];
};

typedef struct Vma Vma;
struct Vma
{
    uint64_t start;
    uint64_t len;
    uint64_t pgoff;
    char perms[8];
    char path[256];
};

typedef struct VmaTable VmaTable;
struct VmaTable
{
    int count;
    Vma vmas[MAX_VMAS];
};

typedef struct ChildRec ChildRec;
struct ChildRec
{
    int idx;
    int is_target;
    char source_base[64];
    int pid;
    int execed;
    int exited;
    long wait4_minflt;
    long wait4_majflt;
    long long obj_bytes;
    int perf_total;
    int pre_total;
    int pre_user;
    int pre_kernel;
    int post_total;
    int post_user;
    int post_kernel;
    int post_fixed_text;
    int post_fixed_ro;
    int post_fixed_bss;
    int post_fixed_other;
    int post_var_stack_u;
    int post_var_stack_k;
    int post_var_other;
    double fork_ts;
    double exec_ts;
    double exit_ts;
    VmaTable vmas;
};

static void die(const char* msg, const char* ctx)
{
    fprintf(stderr, "extract_records error: %s (%s)\n", msg, ctx ? ctx : "-");
    exit(2);
}

static FILE* must_open(const char* path, const char* mode)
{
    FILE* f = fopen(path, mode);
    if (!f)
    {
        die("fopen failed", path);
    }
    return f;
}

static int cmp_sym_addr(const void* a, const void* b)
{
    const ElfSym* sa = (const ElfSym*)a;
    const ElfSym* sb = (const ElfSym*)b;
    int res = 0;
    if (sa->addr < sb->addr)
    {
        res = -1;
    }
    else if (sa->addr > sb->addr)
    {
        res = 1;
    }
    else if (sa->size > sb->size)
    {
        res = -1;
    }
    else if (sa->size < sb->size)
    {
        res = 1;
    }
    return res;
}

static void load_elf_image(ElfImage* img, const char* elf_dir, int pad)
{
    memset(img, 0, sizeof(*img));
    img->pad = pad;

    char path[MAX_PATH_LEN];
    char line[MAX_LINE];
    snprintf(path, sizeof(path), "%s/t7s-p%d.sections.tsv", elf_dir, pad);
    FILE* fs = must_open(path, "r");
    if (!fgets(line, sizeof(line), fs))
    {
        die("empty sections file", path);
    }
    while (fgets(line, sizeof(line), fs))
    {
        if (img->nsec >= MAX_SECS)
        {
            die("too many sections", path);
        }
        ElfSec* s = &img->secs[img->nsec];
        if (sscanf(line, "%47s %" SCNx64 " %" SCNx64 " %" SCNx64 " %15s",
                   s->name, &s->vaddr, &s->file_off, &s->size, s->flags) != 5)
        {
            die("bad section line", line);
        }
        img->nsec += 1;
    }
    fclose(fs);

    snprintf(path, sizeof(path), "%s/t7s-p%d.symbols.tsv", elf_dir, pad);
    FILE* fn = must_open(path, "r");
    if (!fgets(line, sizeof(line), fn))
    {
        die("empty symbols file", path);
    }
    while (fgets(line, sizeof(line), fn))
    {
        if (img->nsym >= MAX_SYMS)
        {
            die("too many symbols", path);
        }
        ElfSym* sym = &img->syms[img->nsym];
        char tbuf[8];
        if (sscanf(line, "%" SCNx64 " %" SCNx64 " %7s %159s",
                   &sym->addr, &sym->size, tbuf, sym->name) != 4)
        {
            die("bad symbol line", line);
        }
        sym->type = tbuf[0];
        img->nsym += 1;
    }
    fclose(fn);
    qsort(img->syms, (size_t)img->nsym, sizeof(ElfSym), cmp_sym_addr);
}

static const ElfSec* find_elf_sec(const ElfImage* img, uint64_t addr)
{
    const ElfSec* found = NULL;
    for (int i = 0; i < img->nsec; i += 1)
    {
        const ElfSec* s = &img->secs[i];
        if (addr >= s->vaddr && addr < s->vaddr + s->size)
        {
            found = s;
            break;
        }
    }
    return found;
}

static const ElfSym* find_elf_sym(const ElfImage* img, uint64_t addr)
{
    const ElfSym* found = NULL;
    for (int i = 0; i < img->nsym; i += 1)
    {
        const ElfSym* sym = &img->syms[i];
        if (addr >= sym->addr && addr < sym->addr + sym->size)
        {
            found = sym;
            break;
        }
        if (sym->addr > addr)
        {
            break;
        }
    }
    return found;
}

static void add_vma(VmaTable* vt, uint64_t start, uint64_t len, uint64_t pgoff,
                    const char* perms, const char* path)
{
    // Replace exact matching start or append
    int slot = -1;
    for (int i = 0; i < vt->count; i += 1)
    {
        if (vt->vmas[i].start == start && vt->vmas[i].len == len)
        {
            slot = i;
            break;
        }
    }
    if (slot < 0)
    {
        if (vt->count >= MAX_VMAS)
        {
            // Evict oldest anonymous VMA if table fills (e.g., repeated 0x9000 clone stacks)
            int evict = 0;
            for (int i = 0; i < vt->count; i += 1)
            {
                if (strcmp(vt->vmas[i].path, "//anon") == 0)
                {
                    evict = i;
                    break;
                }
            }
            memmove(&vt->vmas[evict], &vt->vmas[evict + 1],
                    (size_t)(vt->count - evict - 1) * sizeof(Vma));
            vt->count -= 1;
        }
        slot = vt->count;
        vt->count += 1;
    }
    Vma* v = &vt->vmas[slot];
    v->start = start;
    v->len = len;
    v->pgoff = pgoff;
    snprintf(v->perms, sizeof(v->perms), "%s", perms);
    snprintf(v->path, sizeof(v->path), "%s", path);
}

static const Vma* find_vma(const VmaTable* vt, uint64_t addr)
{
    // Search backwards so most recent mapping at an address wins (e.g., mprotect or reused mmap)
    const Vma* found = NULL;
    for (int i = vt->count - 1; i >= 0; i -= 1)
    {
        const Vma* v = &vt->vmas[i];
        if (addr >= v->start && addr < v->start + v->len)
        {
            found = v;
            break;
        }
    }
    return found;
}

static const char* shorten_dso(const char* path)
{
    const char* res = path;
    if (strncmp(path, "/dev/shm/wf7187-units.", 22) == 0)
    {
        const char* sl = strrchr(path, '/');
        res = sl ? sl + 1 : path;
    }
    else if (strstr(path, "/tools/fault-child") != NULL)
    {
        res = "tools/fault-child";
    }
    return res;
}

static void extract_dso_and_off(const char* paren_tok, char* dso_out, size_t dso_cap,
                                uint64_t* off_out, int* has_off_out)
{
    // paren_tok is e.g. "(/usr/lib/libc.so.6+0xe6e00)" or "([kernel.kallsyms])"
    size_t len = strlen(paren_tok);
    char tmp[256];
    if (len < 2 || paren_tok[0] != '(' || paren_tok[len - 1] != ')')
    {
        die("malformed dso token", paren_tok);
    }
    size_t inner = len - 2;
    if (inner >= sizeof(tmp))
    {
        inner = sizeof(tmp) - 1;
    }
    memcpy(tmp, paren_tok + 1, inner);
    tmp[inner] = '\0';

    char* plus = strstr(tmp, "+0x");
    if (plus)
    {
        *plus = '\0';
        *off_out = strtoull(plus + 3, NULL, 16);
        *has_off_out = 1;
    }
    else
    {
        *off_out = 0;
        *has_off_out = 0;
    }
    snprintf(dso_out, dso_cap, "%s", shorten_dso(tmp));
}

static void parse_list_file(const char* list_path, int expected_count,
                            char bases[MAX_CHILDREN][64], int* target_idx_out)
{
    FILE* f = must_open(list_path, "r");
    char line[MAX_LINE];
    int n = 0;
    int t_idx = 0;
    while (fgets(line, sizeof(line), f))
    {
        size_t len = strlen(line);
        while (len > 0 && (line[len - 1] == '\n' || line[len - 1] == '\r'))
        {
            line[--len] = '\0';
        }
        if (len != 108)
        {
            die("list path length != 108", line);
        }
        if (n >= MAX_CHILDREN)
        {
            die("too many list entries", list_path);
        }
        const char* sl = strrchr(line, '/');
        if (!sl)
        {
            die("missing slash in list entry", line);
        }
        snprintf(bases[n], 64, "%s", sl + 1);
        if (strcmp(sl + 1, "00162.c") == 0)
        {
            if (t_idx != 0)
            {
                die("duplicate 00162.c in list", list_path);
            }
            t_idx = n + 1;
        }
        n += 1;
    }
    fclose(f);
    if (n != expected_count || t_idx == 0)
    {
        die("list count or target mismatch", list_path);
    }
    *target_idx_out = t_idx;
}

static int find_child_by_pid(const ChildRec* children, int nchild, int pid)
{
    int found = -1;
    for (int i = 0; i < nchild; i += 1)
    {
        if (children[i].pid == pid)
        {
            found = i;
            break;
        }
    }
    return found;
}

static void classify_post_fault(const ElfImage* img, const VmaTable* vt,
                                char misc, uint64_t addr, uint64_t ip,
                                ChildRec* ch,
                                char* cat_out, size_t cat_cap,
                                char* sec_out, size_t sec_cap,
                                char* sym_out, size_t sym_cap,
                                uint64_t* sym_off_out,
                                char* vma_desc_out, size_t vma_cap)
{
    if (addr < 0x100000000ULL)
    {
        const ElfSec* sec = find_elf_sec(img, addr);
        const char* sname = sec ? sec->name : (addr == 0x400040ULL ? "ELF" : "UNKNOWN");
        snprintf(sec_out, sec_cap, "%s", sname);
        if (strcmp(sname, ".text") == 0)
        {
            ch->post_fixed_text += 1;
            snprintf(cat_out, cat_cap, "fixed_text");
        }
        else if (strcmp(sname, ".bss") == 0)
        {
            ch->post_fixed_bss += 1;
            snprintf(cat_out, cat_cap, "fixed_bss");
        }
        else if (strcmp(sname, "ELF") == 0 || strcmp(sname, ".cc_ro") == 0 ||
                 strcmp(sname, ".dormant_ro") == 0 || strcmp(sname, ".rodata") == 0)
        {
            ch->post_fixed_ro += 1;
            snprintf(cat_out, cat_cap, "fixed_ro");
        }
        else
        {
            ch->post_fixed_other += 1;
            snprintf(cat_out, cat_cap, "fixed_other");
        }
        if (misc == 'K')
        {
            snprintf(sym_out, sym_cap, "kernel");
            *sym_off_out = 0;
        }
        else
        {
            const ElfSym* es = find_elf_sym(img, ip);
            if (es)
            {
                snprintf(sym_out, sym_cap, "%s", es->name);
                *sym_off_out = ip - es->addr;
            }
            else
            {
                snprintf(sym_out, sym_cap, "-");
                *sym_off_out = 0;
            }
        }
        const Vma* v = find_vma(vt, addr);
        if (v)
        {
            snprintf(vma_desc_out, vma_cap, "%s@+0x%" PRIx64 "(%s)",
                     shorten_dso(v->path), addr - v->start, v->perms);
        }
        else
        {
            snprintf(vma_desc_out, vma_cap, "-");
        }
    }
    else
    {
        const Vma* v = find_vma(vt, addr);
        if (v && strcmp(v->path, "[stack]") == 0)
        {
            uint64_t dist_top = (v->start + v->len) - addr;
            snprintf(sec_out, sec_cap, "[stack]");
            snprintf(vma_desc_out, vma_cap, "[stack]:top-0x%" PRIx64 "(pg%" PRIu64 ")",
                     dist_top, (dist_top - 1) / 4096);
            if (misc == 'K')
            {
                ch->post_var_stack_k += 1;
                snprintf(cat_out, cat_cap, "var_stack_k");
            }
            else
            {
                ch->post_var_stack_u += 1;
                snprintf(cat_out, cat_cap, "var_stack_u");
            }
        }
        else
        {
            ch->post_var_other += 1;
            snprintf(cat_out, cat_cap, "var_other");
            snprintf(sec_out, sec_cap, "%s", v ? shorten_dso(v->path) : "unmapped");
            if (v)
            {
                snprintf(vma_desc_out, vma_cap, "%s@+0x%" PRIx64 "(len=0x%" PRIx64 ",%s)",
                         shorten_dso(v->path), addr - v->start, v->len, v->perms);
            }
            else
            {
                snprintf(vma_desc_out, vma_cap, "unmapped");
            }
        }
        if (misc == 'K')
        {
            snprintf(sym_out, sym_cap, "kernel");
            *sym_off_out = 0;
        }
        else if (ip < 0x100000000ULL)
        {
            const ElfSym* es = find_elf_sym(img, ip);
            if (es)
            {
                snprintf(sym_out, sym_cap, "%s", es->name);
                *sym_off_out = ip - es->addr;
            }
            else
            {
                snprintf(sym_out, sym_cap, "-");
                *sym_off_out = 0;
            }
        }
        else
        {
            snprintf(sym_out, sym_cap, "high_ip");
            *sym_off_out = 0;
        }
    }
}

typedef struct RunSpec RunSpec;
struct RunSpec
{
    char block[32];
    int pad;
    int wave;
    int round;
    char order[4];
    int copy_idx;
    int tpos;
    char kind;
};

static void process_run(const char* blocks_dir, const char* lists_dir,
                        const ElfImage* img, const RunSpec* rs,
                        FILE* f_runs, FILE* f_children, FILE* f_preexec,
                        FILE* f_target_ev, FILE* f_target_mmap,
                        FILE* f_pos1_filler, FILE* f_libc_win)
{
    int expected_count = (rs->pad == 0) ? 23 : (rs->pad == 3168 ? 25 : 28);
    char list_path[MAX_PATH_LEN];
    snprintf(list_path, sizeof(list_path), "%s/%c0-%d", lists_dir, rs->kind, rs->pad);
    char bases[MAX_CHILDREN][64];
    int target_idx = 0;
    parse_list_file(list_path, expected_count, bases, &target_idx);

    char copy_name[16];
    snprintf(copy_name, sizeof(copy_name), "a00c%02d", rs->copy_idx);

    char tag[32];
    snprintf(tag, sizeof(tag), "r%02d_%c_%d", rs->round, rs->kind, rs->tpos);

    // Read .out (wait4 per-child counts)
    static ChildRec children[MAX_CHILDREN];
    memset(children, 0, sizeof(children));
    for (int i = 0; i < expected_count; i += 1)
    {
        children[i].idx = i + 1;
        children[i].is_target = (i + 1 == target_idx) ? 1 : 0;
        memcpy(children[i].source_base, bases[i], sizeof(children[i].source_base));
    }

    char path[MAX_PATH_LEN];
    char line[MAX_LINE];
    snprintf(path, sizeof(path), "%s/%s/%s.out", blocks_dir, rs->block, tag);
    FILE* fout = must_open(path, "r");
    int out_rows = 0;
    long wait4_sum = 0;
    while (fgets(line, sizeof(line), fout))
    {
        int idx = 0;
        long wmin = 0;
        long wmaj = 0;
        long long obytes = 0;
        if (sscanf(line, "%d %ld %ld %lld", &idx, &wmin, &wmaj, &obytes) != 4)
        {
            die("bad .out line", path);
        }
        if (idx != out_rows + 1 || idx > expected_count)
        {
            die("out-of-order child idx in .out", path);
        }
        children[idx - 1].wait4_minflt = wmin;
        children[idx - 1].wait4_majflt = wmaj;
        children[idx - 1].obj_bytes = obytes;
        wait4_sum += wmin;
        out_rows += 1;
    }
    fclose(fout);
    if (out_rows != expected_count)
    {
        die("wrong child count in .out", path);
    }

    // Read .err (VERIFY_START, VERIFY_DONE, RUSAGE)
    snprintf(path, sizeof(path), "%s/%s/%s.err", blocks_dir, rs->block, tag);
    FILE* ferr = must_open(path, "r");
    unsigned long long copy_ino = 0;
    char list_sha[80] = { 0 };
    long self_minflt = -1;
    long self_majflt = -1;
    long child_minflt_ru = -1;
    long child_majflt_ru = -1;
    int got_start = 0;
    int got_done = 0;
    int got_rusage = 0;
    while (fgets(line, sizeof(line), ferr))
    {
        if (strncmp(line, "VERIFY_START ", 13) == 0)
        {
            char binp[256];
            char pfx[16];
            int argc_v = 0;
            size_t sptrs = 0;
            size_t sbytes = 0;
            int eprocs = 0;
            if (sscanf(line, "VERIFY_START bin=%255s ino=%llu prefix=%15s argc=%d stack_ptrs=%zu stack_bytes=%zu expected_procs=%d list_sha256=%64s",
                       binp, &copy_ino, pfx, &argc_v, &sptrs, &sbytes, &eprocs, list_sha) != 8)
            {
                die("bad VERIFY_START", line);
            }
            if (strcmp(pfx, "00") != 0 || argc_v != 7 || sptrs != 12 || sbytes != 332 || eprocs != expected_count)
            {
                die("VERIFY_START shape mismatch", line);
            }
            const char* bbase = strrchr(binp, '/');
            if (!bbase || strcmp(bbase + 1, copy_name) != 0)
            {
                die("VERIFY_START copy_name mismatch", line);
            }
            got_start = 1;
        }
        else if (strncmp(line, "VERIFY_DONE ", 12) == 0)
        {
            int sp = 0;
            char sha2[80] = { 0 };
            if (sscanf(line, "VERIFY_DONE spawned_processes=%d list_sha256=%64s", &sp, sha2) != 2 ||
                sp != expected_count || strcmp(sha2, list_sha) != 0)
            {
                die("VERIFY_DONE mismatch", line);
            }
            got_done = 1;
        }
        else if (strncmp(line, "RUSAGE ", 7) == 0)
        {
            if (sscanf(line, "RUSAGE self_minflt=%ld self_majflt=%ld child_minflt=%ld child_majflt=%ld",
                       &self_minflt, &self_majflt, &child_minflt_ru, &child_majflt_ru) != 4)
            {
                die("bad RUSAGE line", line);
            }
            got_rusage = 1;
        }
    }
    fclose(ferr);
    if (!got_start || !got_done || !got_rusage || child_minflt_ru != wait4_sum || child_majflt_ru != 0)
    {
        die("err receipt reconciliation failed", path);
    }

    // Read .stats (perf report -D tail summary)
    snprintf(path, sizeof(path), "%s/%s/%s.stats", blocks_dir, rs->block, tag);
    FILE* fst = must_open(path, "r");
    long perf_lost = 0;
    long perf_lost_samples = 0;
    long perf_total_samples = 0;
    int got_total = 0;
    while (fgets(line, sizeof(line), fst))
    {
        long val = 0;
        if (strstr(line, "TOTAL events:") != NULL)
        {
            got_total = 1;
        }
        else if (strstr(line, "LOST_SAMPLES events:") != NULL &&
                 sscanf(strstr(line, "LOST_SAMPLES events:"), "LOST_SAMPLES events: %ld", &val) == 1)
        {
            perf_lost_samples = val;
        }
        else if (strstr(line, "LOST events:") != NULL &&
                 sscanf(strstr(line, "LOST events:"), "LOST events: %ld", &val) == 1)
        {
            perf_lost = val;
        }
        else if (strstr(line, "SAMPLE events:") != NULL &&
                 sscanf(strstr(line, "SAMPLE events:"), "SAMPLE events: %ld", &val) == 1)
        {
            perf_total_samples = val;
        }
    }
    fclose(fst);
    if (!got_total || perf_lost != 0 || perf_lost_samples != 0)
    {
        die("perf stats invalid or lost events", path);
    }

    // Parse .script
    snprintf(path, sizeof(path), "%s/%s/%s.script", blocks_dir, rs->block, tag);
    FILE* fsc = must_open(path, "r");
    int launcher_pid = -1;
    int nforks = 0;
    int nexecs = 0;
    int nexits = 0;
    int seen_first_fork = 0;
    VmaTable launcher_vmas;
    memset(&launcher_vmas, 0, sizeof(launcher_vmas));
    uint64_t launcher_libc_win_mask = 0; // bit per 64 KiB window 0x000000..0x3f0000
    int seq_per_child[MAX_CHILDREN];
    memset(seq_per_child, 0, sizeof(seq_per_child));

    while (fgets(line, sizeof(line), fsc))
    {
        size_t len = strlen(line);
        while (len > 0 && (line[len - 1] == '\n' || line[len - 1] == '\r'))
        {
            line[--len] = '\0';
        }
        if (len == 0)
        {
            continue;
        }

        if (strstr(line, "PERF_RECORD_LOST") != NULL)
        {
            die("PERF_RECORD_LOST in script", path);
        }

        const char* p_comm_exec = strstr(line, "PERF_RECORD_COMM exec:");
        if (p_comm_exec != NULL)
        {
            char cname[64];
            int cpid = 0;
            int ctid = 0;
            double ts = 0.0;
            // extract timestamp before ": PERF_RECORD_COMM"
            const char* colon = strstr(line, ": PERF_RECORD_COMM");
            if (colon)
            {
                const char* q = colon;
                while (q > line && !isspace((unsigned char)q[-1]))
                {
                    q -= 1;
                }
                ts = strtod(q, NULL);
            }
            if (sscanf(p_comm_exec, "PERF_RECORD_COMM exec: %63[^:]:%d/%d", cname, &cpid, &ctid) != 3)
            {
                die("bad PERF_RECORD_COMM exec", line);
            }
            if (strcmp(cname, "fault-child") == 0)
            {
                launcher_pid = cpid;
                launcher_vmas.count = 0;
            }
            else if (strcmp(cname, copy_name) == 0)
            {
                int ci = find_child_by_pid(children, nforks, cpid);
                if (ci < 0)
                {
                    die("COMM exec for unknown child pid", line);
                }
                children[ci].execed = 1;
                children[ci].exec_ts = ts;
                children[ci].vmas.count = 0;
                nexecs += 1;
            }
            continue;
        }

        if (strstr(line, "PERF_RECORD_COMM:") != NULL)
        {
            continue;
        }

        const char* p_fork = strstr(line, "PERF_RECORD_FORK(");
        if (p_fork != NULL)
        {
            int cpid = 0;
            int ctid = 0;
            int ppid = 0;
            int ptid = 0;
            double ts = 0.0;
            const char* colon = strstr(line, ": PERF_RECORD_FORK");
            if (colon)
            {
                const char* q = colon;
                while (q > line && !isspace((unsigned char)q[-1]))
                {
                    q -= 1;
                }
                ts = strtod(q, NULL);
            }
            if (sscanf(p_fork, "PERF_RECORD_FORK(%d:%d):(%d:%d)", &cpid, &ctid, &ppid, &ptid) != 4)
            {
                die("bad PERF_RECORD_FORK", line);
            }
            if (ppid == launcher_pid)
            {
                if (nforks >= expected_count)
                {
                    die("too many child forks", path);
                }
                children[nforks].pid = cpid;
                children[nforks].fork_ts = ts;
                nforks += 1;
                seen_first_fork = 1;
            }
            continue;
        }

        const char* p_exit = strstr(line, "PERF_RECORD_EXIT(");
        if (p_exit != NULL)
        {
            int cpid = 0;
            int ctid = 0;
            int ppid = 0;
            int ptid = 0;
            double ts = 0.0;
            const char* colon = strstr(line, ": PERF_RECORD_EXIT");
            if (colon)
            {
                const char* q = colon;
                while (q > line && !isspace((unsigned char)q[-1]))
                {
                    q -= 1;
                }
                ts = strtod(q, NULL);
            }
            if (sscanf(p_exit, "PERF_RECORD_EXIT(%d:%d):(%d:%d)", &cpid, &ctid, &ppid, &ptid) != 4)
            {
                die("bad PERF_RECORD_EXIT", line);
            }
            int ci = find_child_by_pid(children, nforks, cpid);
            if (ci >= 0)
            {
                children[ci].exited = 1;
                children[ci].exit_ts = ts;
                nexits += 1;
            }
            continue;
        }

        const char* p_mmap = strstr(line, "PERF_RECORD_MMAP2 ");
        if (p_mmap != NULL)
        {
            int mpid = 0;
            int mtid = 0;
            uint64_t mstart = 0;
            uint64_t mlen = 0;
            uint64_t mpgoff = 0;
            if (sscanf(p_mmap, "PERF_RECORD_MMAP2 %d/%d: [0x%" SCNx64 "(0x%" SCNx64 ") @ 0x%" SCNx64,
                       &mpid, &mtid, &mstart, &mlen, &mpgoff) != 5)
            {
                // pgoff can be "0" without 0x prefix
                if (sscanf(p_mmap, "PERF_RECORD_MMAP2 %d/%d: [0x%" SCNx64 "(0x%" SCNx64 ") @ %" SCNx64,
                           &mpid, &mtid, &mstart, &mlen, &mpgoff) != 5)
                {
                    die("bad PERF_RECORD_MMAP2 header", line);
                }
            }
            const char* rbr = strstr(p_mmap, "]: ");
            if (!rbr)
            {
                die("missing ]: in MMAP2", line);
            }
            char perms[8] = { 0 };
            char mpath[256] = { 0 };
            if (sscanf(rbr + 3, "%7s %255s", perms, mpath) != 2)
            {
                die("bad MMAP2 perms/path", line);
            }
            if (mpid == launcher_pid)
            {
                add_vma(&launcher_vmas, mstart, mlen, mpgoff, perms, mpath);
                // Record launcher's key mappings (libc, ld-linux, fault-child, clone stack 0x9000) for every run
                if ((strstr(mpath, "libc.so.6") || strstr(mpath, "ld-linux") ||
                                      strstr(mpath, "fault-child") || (strcmp(mpath, "//anon") == 0 && mlen == 0x9000)))
                {
                    fprintf(f_target_mmap, "%s\t%d\t%d\t%c\tlauncher\t%d\t0x%" PRIx64 "\t0x%" PRIx64 "\t0x%" PRIx64 "\t%s\t%s\n",
                            rs->block, rs->pad, rs->round, rs->kind, mpid, mstart, mlen, mpgoff, perms, shorten_dso(mpath));
                }
            }
            else
            {
                int ci = find_child_by_pid(children, nforks, mpid);
                if (ci >= 0)
                {
                    add_vma(&children[ci].vmas, mstart, mlen, mpgoff, perms, mpath);
                    if (children[ci].is_target)
                    {
                        fprintf(f_target_mmap, "%s\t%d\t%d\t%c\ttarget\t%d\t0x%" PRIx64 "\t0x%" PRIx64 "\t0x%" PRIx64 "\t%s\t%s\n",
                                rs->block, rs->pad, rs->round, rs->kind, mpid, mstart, mlen, mpgoff, perms, shorten_dso(mpath));
                    }
                }
            }
            continue;
        }

        if (strstr(line, "PERF_RECORD_") != NULL)
        {
            continue;
        }

        // Sample line:
        // comm pid/tid misc time: period addr addr_sym (addr_dso) ip ip_sym (ip_dso)
        char comm[64];
        int spid = 0;
        int stid = 0;
        char misc_s[8];
        char time_s[32];
        long period = 0;
        uint64_t addr = 0;
        char addr_sym[128];
        char addr_dso_tok[256];
        uint64_t ip = 0;
        char ip_sym[128];
        char ip_dso_tok[256];
        int nf = sscanf(line, "%63s %d/%d %7s %31s %ld %" SCNx64 " %127s %255s %" SCNx64 " %127s %255s",
                        comm, &spid, &stid, misc_s, time_s, &period,
                        &addr, addr_sym, addr_dso_tok, &ip, ip_sym, ip_dso_tok);
        if (nf != 12 || period != 1)
        {
            die("bad sample line", line);
        }
        char misc = misc_s[0];
        char addr_dso[128];
        char ip_dso[128];
        uint64_t addr_dso_off = 0;
        uint64_t ip_dso_off = 0;
        int has_aoff = 0;
        int has_ioff = 0;
        extract_dso_and_off(addr_dso_tok, addr_dso, sizeof(addr_dso), &addr_dso_off, &has_aoff);
        extract_dso_and_off(ip_dso_tok, ip_dso, sizeof(ip_dso), &ip_dso_off, &has_ioff);

        // Track launcher's own libc 64 KiB windows touched before child 1 fork
        if (spid == launcher_pid && !seen_first_fork && strcmp(comm, "fault-child") == 0)
        {
            if (strcmp(addr_dso, "/usr/lib/libc.so.6") == 0 && has_aoff)
            {
                uint64_t w = addr_dso_off >> 16;
                if (w < 64)
                {
                    launcher_libc_win_mask |= (1ULL << w);
                }
            }
            if (strcmp(ip_dso, "/usr/lib/libc.so.6") == 0 && has_ioff)
            {
                uint64_t w = ip_dso_off >> 16;
                if (w < 64)
                {
                    launcher_libc_win_mask |= (1ULL << w);
                }
            }
            continue;
        }

        int ci = find_child_by_pid(children, nforks, spid);
        if (ci < 0)
        {
            continue;
        }
        ChildRec* ch = &children[ci];
        ch->perf_total += 1;
        seq_per_child[ci] += 1;
        int seq = seq_per_child[ci];

        if (!ch->execed)
        {
            ch->pre_total += 1;
            if (misc == 'K')
            {
                ch->pre_kernel += 1;
            }
            else
            {
                ch->pre_user += 1;
            }
            const Vma* av = find_vma(&launcher_vmas, addr);
            const Vma* iv = find_vma(&launcher_vmas, ip);
            char av_desc[160];
            char iv_desc[160];
            if (av)
            {
                if (strcmp(av->path, "//anon") == 0)
                {
                    snprintf(av_desc, sizeof(av_desc), "//anon:off=0x%" PRIx64 "/len=0x%" PRIx64 "(top-0x%" PRIx64 ")",
                             addr - av->start, av->len, (av->start + av->len) - addr);
                }
                else
                {
                    snprintf(av_desc, sizeof(av_desc), "%s+0x%" PRIx64 "(%s)",
                             shorten_dso(av->path), (addr - av->start) + av->pgoff, av->perms);
                }
            }
            else
            {
                snprintf(av_desc, sizeof(av_desc), "%s+0x%" PRIx64, addr_dso, addr_dso_off);
            }
            if (iv)
            {
                snprintf(iv_desc, sizeof(iv_desc), "%s+0x%" PRIx64 "(%s)",
                         shorten_dso(iv->path), (ip - iv->start) + iv->pgoff, iv->perms);
            }
            else
            {
                snprintf(iv_desc, sizeof(iv_desc), "%s+0x%" PRIx64, ip_dso, ip_dso_off);
            }

            // Record EVERY pre-exec event across ALL 5,472 children!
            fprintf(f_preexec, "%s\t%d\t%d\t%c\t%d\t%d\t%s\t%d\t%d\t%c\t%" PRIx64 "\t%" PRIx64 "\t%s\t%s\t%s\n",
                    rs->block, rs->pad, rs->round, rs->kind, ch->idx, ch->is_target,
                    ch->source_base, ch->pid, seq, misc, addr, ip, av_desc, iv_desc, ip_sym);

            if (ch->is_target)
            {
                fprintf(f_target_ev, "%s\t%d\t%d\t%c\t%d\t%d\tP\t%c\tpre_exec\t%s\t%" PRIx64 "\t%" PRIx64 "\t%s\t%s\t%s\n",
                        rs->block, rs->pad, rs->round, rs->kind, ch->idx, seq, misc,
                        av ? shorten_dso(av->path) : addr_dso, addr, ip, av_desc, iv_desc, ip_sym);
            }
            if (!ch->is_target && ch->idx == 1 && rs->wave == 0)
            {
                fprintf(f_pos1_filler, "%s\t%d\t%d\t%c\t%s\t%d\tP\t%c\tpre_exec\t%s\t%" PRIx64 "\t%" PRIx64 "\t%s\t%s\t%s\n",
                        rs->block, rs->pad, rs->round, rs->kind, ch->source_base, seq, misc,
                        av ? shorten_dso(av->path) : addr_dso, addr, ip, av_desc, iv_desc, ip_sym);
            }
        }
        else
        {
            ch->post_total += 1;
            if (misc == 'K')
            {
                ch->post_kernel += 1;
            }
            else
            {
                ch->post_user += 1;
            }
            char cat[32];
            char sec[48];
            char esym[160];
            uint64_t esym_off = 0;
            char vdesc[160];
            classify_post_fault(img, &ch->vmas, misc, addr, ip, ch,
                                cat, sizeof(cat), sec, sizeof(sec),
                                esym, sizeof(esym), &esym_off, vdesc, sizeof(vdesc));

            if (ch->is_target || (!ch->is_target && ch->idx == 1 && rs->wave == 0))
            {
                char sym_fmt[320];
                if (misc == 'K')
                {
                    snprintf(sym_fmt, sizeof(sym_fmt), "%s(%s)", ip_sym, ip_dso);
                }
                else if (strcmp(esym, "-") != 0)
                {
                    snprintf(sym_fmt, sizeof(sym_fmt), "%s+0x%" PRIx64, esym, esym_off);
                }
                else
                {
                    snprintf(sym_fmt, sizeof(sym_fmt), "%s(%s)", ip_sym, ip_dso);
                }
                if (ch->is_target)
                {
                    fprintf(f_target_ev, "%s\t%d\t%d\t%c\t%d\t%d\tE\t%c\t%s\t%s\t%" PRIx64 "\t%" PRIx64 "\t%s\t%s\t%s\n",
                            rs->block, rs->pad, rs->round, rs->kind, ch->idx, seq, misc,
                            cat, sec, addr, ip, vdesc, ip_dso, sym_fmt);
                }
                else
                {
                    fprintf(f_pos1_filler, "%s\t%d\t%d\t%c\t%s\t%d\tE\t%c\t%s\t%s\t%" PRIx64 "\t%" PRIx64 "\t%s\t%s\t%s\n",
                            rs->block, rs->pad, rs->round, rs->kind, ch->source_base, seq, misc,
                            cat, sec, addr, ip, vdesc, ip_dso, sym_fmt);
                }
            }
        }
    }
    fclose(fsc);

    if (launcher_pid <= 0 || nforks != expected_count || nexecs != expected_count || nexits != expected_count)
    {
        die("fork/exec/exit count mismatch", path);
    }

    fprintf(f_runs, "%s\t%d\t%d\t%s\t%d\t%c\t%s\t%llu\t%d\t%d\t%s\t%d\t%ld\t%ld\t%ld\t%ld\t%ld\t%ld\t%d\t%d\t%d\t%ld\n",
            rs->block, rs->pad, rs->round, rs->order, rs->tpos, rs->kind, copy_name, copy_ino,
            expected_count, target_idx, list_sha, launcher_pid,
            self_minflt, self_majflt, child_minflt_ru, child_majflt_ru,
            perf_lost, perf_lost_samples, nforks, nexecs, nexits, perf_total_samples);

    // Bit 14 = window 0x0e0000 (0xe0000..0xeffff containing execve at 0xe6e00)
    int hit_0e = (launcher_libc_win_mask & (1ULL << 14)) ? 1 : 0;
    int hit_10 = (launcher_libc_win_mask & (1ULL << 16)) ? 1 : 0;
    int hit_11 = (launcher_libc_win_mask & (1ULL << 17)) ? 1 : 0;
    int hit_12 = (launcher_libc_win_mask & (1ULL << 18)) ? 1 : 0;
    fprintf(f_libc_win, "%s\t%d\t%d\t%c\t%d\t0x%016" PRIx64 "\t%d\t%d\t%d\t%d\n",
            rs->block, rs->pad, rs->round, rs->kind, launcher_pid,
            launcher_libc_win_mask, hit_0e, hit_10, hit_11, hit_12);

    for (int i = 0; i < expected_count; i += 1)
    {
        const ChildRec* ch = &children[i];
        long delta = ch->wait4_minflt - ch->perf_total;
        fprintf(f_children, "%s\t%d\t%d\t%s\t%d\t%c\t%s\t%d\t%d\t%s\t%d\t%ld\t%ld\t%lld\t%d\t%ld\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\n",
                rs->block, rs->pad, rs->round, rs->order, rs->tpos, rs->kind, copy_name,
                ch->idx, ch->is_target, ch->source_base, ch->pid,
                ch->wait4_minflt, ch->wait4_majflt, ch->obj_bytes,
                ch->perf_total, delta,
                ch->pre_total, ch->pre_user, ch->pre_kernel,
                ch->post_total, ch->post_user, ch->post_kernel,
                ch->post_fixed_text, ch->post_fixed_ro, ch->post_fixed_bss, ch->post_fixed_other,
                ch->post_var_stack_u, ch->post_var_stack_k, ch->post_var_other);
    }
}

int main(int argc, char** argv)
{
    if (argc != 5)
    {
        fprintf(stderr, "usage: extract_records BLOCKS_DIR LISTS_DIR ELF_DIR OUT_RECORDS_DIR\n");
        return 2;
    }
    const char* blocks_dir = argv[1];
    const char* lists_dir = argv[2];
    const char* elf_dir = argv[3];
    const char* out_dir = argv[4];

    static const int pads[3] = { 0, 3168, 3696 };
    static const char* const orders[6] = { "FBL", "FLB", "BFL", "BLF", "LFB", "LBF" };

    static ElfImage imgs[3];
    for (int p = 0; p < 3; p += 1)
    {
        load_elf_image(&imgs[p], elf_dir, pads[p]);
    }

    char path[MAX_PATH_LEN];
    snprintf(path, sizeof(path), "%s/runs.tsv", out_dir);
    FILE* f_runs = must_open(path, "w");
    fprintf(f_runs, "block\tpad\tround\torder\ttriplet_pos\tlist_kind\tcopy_name\tcopy_ino\tcount\ttarget_idx\tlist_sha256\tlauncher_pid\tself_minflt\tself_majflt\tchild_minflt_sum\tchild_majflt_sum\tperf_lost\tperf_lost_samples\tperf_forks\tperf_execs\tperf_exits\tperf_samples\n");

    snprintf(path, sizeof(path), "%s/launcher-libc-windows.tsv", out_dir);
    FILE* f_libc_win = must_open(path, "w");
    fprintf(f_libc_win, "block\tpad\tround\tlist_kind\tlauncher_pid\tlibc_win_mask\thit_0e0000\thit_100000\thit_110000\thit_120000\n");

    for (int p = 0; p < 3; p += 1)
    {
        int pad = pads[p];
        snprintf(path, sizeof(path), "%s/children-p%d.tsv", out_dir, pad);
        FILE* f_ch = must_open(path, "w");
        fprintf(f_ch, "block\tpad\tround\torder\ttriplet_pos\tlist_kind\tcopy_name\tchild_idx\tis_target\tsource_base\tchild_pid\twait4_minflt\twait4_majflt\tobj_bytes\tperf_total\twait4_minus_perf\tpre_total\tpre_user\tpre_kernel\tpost_total\tpost_user\tpost_kernel\tpost_fixed_text\tpost_fixed_ro\tpost_fixed_bss\tpost_fixed_other\tpost_var_stack_u\tpost_var_stack_k\tpost_var_other\n");

        snprintf(path, sizeof(path), "%s/preexec-p%d.tsv", out_dir, pad);
        FILE* f_pre = must_open(path, "w");
        fprintf(f_pre, "block\tpad\tround\tlist_kind\tchild_idx\tis_target\tsource_base\tchild_pid\tseq\tmisc\taddr\tip\taddr_vma\tip_vma\tip_sym\n");

        snprintf(path, sizeof(path), "%s/target-mmaps-p%d.tsv", out_dir, pad);
        FILE* f_mm = must_open(path, "w");
        fprintf(f_mm, "block\tpad\tround\tlist_kind\trole\tpid\tstart\tlen\tpgoff\tperms\tpath\n");

        snprintf(path, sizeof(path), "%s/pos1-fillers-p%d.tsv", out_dir, pad);
        FILE* f_p1 = must_open(path, "w");
        fprintf(f_p1, "block\tpad\tround\tlist_kind\tsource_base\tseq\tphase\tmisc\tcategory\tsection\taddr\tip\taddr_vma\tip_dso\tip_sym\n");

        FILE* f_tev[2];
        for (int half = 0; half < 2; half += 1)
        {
            snprintf(path, sizeof(path), "%s/target-events-p%d-w%s.tsv", out_dir, pad, half == 0 ? "01" : "23");
            f_tev[half] = must_open(path, "w");
            fprintf(f_tev[half], "block\tpad\tround\tlist_kind\tchild_idx\tseq\tphase\tmisc\tcategory\tsection\taddr\tip\taddr_vma\tip_dso\tip_sym\n");
        }

        for (int w = 0; w < 4; w += 1)
        {
            for (int j = 0; j < 6; j += 1)
            {
                int r = w * 6 + j;
                int cidx = (j + w) % 4;
                for (int tpos = 0; tpos < 3; tpos += 1)
                {
                    RunSpec rs;
                    memset(&rs, 0, sizeof(rs));
                    snprintf(rs.block, sizeof(rs.block), "p%d_w%d", pad, w);
                    rs.pad = pad;
                    rs.wave = w;
                    rs.round = r;
                    snprintf(rs.order, sizeof(rs.order), "%s", orders[j]);
                    rs.copy_idx = cidx;
                    rs.tpos = tpos;
                    rs.kind = orders[j][tpos];
                    process_run(blocks_dir, lists_dir, &imgs[p], &rs,
                                f_runs, f_ch, f_pre, f_tev[w / 2], f_mm, f_p1, f_libc_win);
                }
            }
        }

        fclose(f_ch);
        fclose(f_pre);
        fclose(f_mm);
        fclose(f_p1);
        fclose(f_tev[0]);
        fclose(f_tev[1]);
    }

    fclose(f_runs);
    fclose(f_libc_win);
    printf("EXTRACT_OK\n");
    return 0;
}
