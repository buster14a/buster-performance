// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Standalone C17 extractor for Buster #7187 disputed startup comparisons trace:
//   t6p vs t6s (-O0) on 00068.c pad 0 (pos 4/23) and 00181.c pad 1056 (pos 21/29).
// Parses raw perf script + fault-child .out/.err/.stats + static ELF tables
// into compact, checkable TSV records with full symbol/page and read-vs-fetch
// classification for every target event and all 2,912 spawned children.
#define _POSIX_C_SOURCE 200809L
#include <ctype.h>
#include <errno.h>
#include <inttypes.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum
{
    MAX_SECS = 64,
    MAX_SYMS = 24576,
    MAX_VMAS = 256,
    MAX_CHILDREN = 40,
    MAX_ROUNDS = 28,
    MAX_LINE = 4096,
    MAX_PATH_LEN = 512,
};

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
    char name[192];
};

typedef struct ElfImage ElfImage;
struct ElfImage
{
    int pad;
    int arm_idx; // 0 = t6p, 1 = t6s
    int nsec;
    int nsym;
    uint64_t min_sec_vaddr;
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
    int post_fixed_data;
    int post_fixed_bss;
    int post_fixed_other;
    int post_var_stack_u;
    int post_var_stack_k;
    int post_var_other;
    VmaTable vmas;
};

typedef struct SchedRow SchedRow;
struct SchedRow
{
    int wave;
    int round;
    int cycle;
    int row;
    int rot;
    int copy_idx;
    int orig_pos_t6p;
    int orig_pos_t6s;
    char rel_order[4];
    char first_arm[8];
    char second_arm[8];
    char first_copy[16];
    char second_copy[16];
};

static void die(const char* msg, const char* ctx)
{
    fprintf(stderr, "extract_trace error: %s (%s)\n", msg, ctx ? ctx : "-");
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
    else if (sa->size < sb->size)
    {
        res = -1;
    }
    else if (sa->size > sb->size)
    {
        res = 1;
    }
    else
    {
        res = strcmp(sa->name, sb->name);
    }
    return res;
}

static void load_elf_image(ElfImage* img, const char* elf_dir, const char* arm, int arm_idx, int pad)
{
    memset(img, 0, sizeof(*img));
    img->pad = pad;
    img->arm_idx = arm_idx;
    img->min_sec_vaddr = UINT64_MAX;

    char path[MAX_PATH_LEN];
    char line[MAX_LINE];
    snprintf(path, sizeof(path), "%s/%s-p%d.sections.tsv", elf_dir, arm, pad);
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
        if (s->vaddr >= 0x400000ULL && s->vaddr < img->min_sec_vaddr)
        {
            img->min_sec_vaddr = s->vaddr;
        }
        img->nsec += 1;
    }
    fclose(fs);

    snprintf(path, sizeof(path), "%s/%s-p%d.symbols.tsv", elf_dir, arm, pad);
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
        if (sscanf(line, "%" SCNx64 " %" SCNx64 " %7s %191s",
                   &sym->addr, &sym->size, tbuf, sym->name) != 4)
        {
            die("bad symbol line", line);
        }
        sym->type = tbuf[0];
        // Ignore TLS offsets below 0x1000 so virtual-address matching stays exact
        if (sym->addr >= 0x1000ULL)
        {
            img->nsym += 1;
        }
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
        if (s->size > 0 && addr >= s->vaddr && addr < s->vaddr + s->size)
        {
            found = s;
            break;
        }
    }
    return found;
}

static const ElfSym* find_elf_sym(const ElfImage* img, uint64_t addr)
{
    const ElfSym* best = NULL;
    for (int i = 0; i < img->nsym; i += 1)
    {
        const ElfSym* sym = &img->syms[i];
        if (sym->addr > addr)
        {
            break;
        }
        if (sym->size > 0 && addr >= sym->addr && addr < sym->addr + sym->size)
        {
            if (!best || sym->size < best->size ||
                (sym->size == best->size && strcmp(sym->name, best->name) < 0))
            {
                best = sym;
            }
        }
    }
    return best;
}

static void add_vma(VmaTable* vt, uint64_t start, uint64_t len, uint64_t pgoff,
                    const char* perms, const char* path)
{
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

static void load_schedule(const char* pins_dir, SchedRow sched[MAX_ROUNDS])
{
    char path[MAX_PATH_LEN];
    snprintf(path, sizeof(path), "%s/schedule-28.tsv", pins_dir);
    FILE* f = must_open(path, "r");
    char line[MAX_LINE];
    if (!fgets(line, sizeof(line), f))
    {
        die("empty schedule-28.tsv", path);
    }
    int n = 0;
    while (fgets(line, sizeof(line), f))
    {
        if (n >= MAX_ROUNDS)
        {
            die("too many schedule rows", path);
        }
        SchedRow* s = &sched[n];
        if (sscanf(line, "%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%3s\t%7s\t%7s\t%15s\t%15s",
                   &s->wave, &s->round, &s->cycle, &s->row, &s->rot, &s->copy_idx,
                   &s->orig_pos_t6p, &s->orig_pos_t6s, s->rel_order,
                   s->first_arm, s->second_arm, s->first_copy, s->second_copy) != 13 ||
            s->round != n)
        {
            die("bad schedule-28.tsv row", line);
        }
        n += 1;
    }
    fclose(f);
    if (n != MAX_ROUNDS)
    {
        die("schedule-28.tsv row count != 28", path);
    }
}

static void parse_list_file(const char* list_path, int expected_count, const char* target_file,
                            int expected_target_pos, char bases[MAX_CHILDREN][64])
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
        if (strcmp(sl + 1, target_file) == 0)
        {
            if (t_idx != 0)
            {
                die("duplicate target in list", list_path);
            }
            t_idx = n + 1;
        }
        n += 1;
    }
    fclose(f);
    if (n != expected_count || t_idx != expected_target_pos)
    {
        die("list count or target position mismatch", list_path);
    }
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
                                char* access_out, size_t access_cap,
                                char* cat_out, size_t cat_cap,
                                char* sec_out, size_t sec_cap,
                                uint64_t* sec_off_out,
                                char* asym_out, size_t asym_cap,
                                char* isym_out, size_t isym_cap,
                                const char* raw_ip_sym, const char* raw_ip_dso,
                                char* vma_desc_out, size_t vma_cap)
{
    const Vma* v = find_vma(vt, addr);

    if (addr < 0x100000000ULL)
    {
        const ElfSec* sec = find_elf_sec(img, addr);
        const char* sname = "UNKNOWN";
        int is_exec = 0;
        int is_write = 0;
        uint64_t soff = 0;
        if (sec)
        {
            sname = sec->name;
            soff = addr - sec->vaddr;
            is_exec = (strchr(sec->flags, 'X') != NULL);
            is_write = (strchr(sec->flags, 'W') != NULL);
        }
        else if (addr >= 0x400000ULL && addr < img->min_sec_vaddr)
        {
            sname = "ELF";
            soff = addr - 0x400000ULL;
        }
        *sec_off_out = soff;
        snprintf(sec_out, sec_cap, "%s", sname);

        if (is_exec)
        {
            ch->post_fixed_text += 1;
            snprintf(cat_out, cat_cap, "fixed_text");
        }
        else if (strcmp(sname, ".bss") == 0 || strcmp(sname, ".tbss") == 0)
        {
            ch->post_fixed_bss += 1;
            snprintf(cat_out, cat_cap, "fixed_bss");
        }
        else if (is_write)
        {
            ch->post_fixed_data += 1;
            snprintf(cat_out, cat_cap, "fixed_data");
        }
        else if (strcmp(sname, "ELF") == 0 || (sec && strchr(sec->flags, 'A') != NULL))
        {
            ch->post_fixed_ro += 1;
            snprintf(cat_out, cat_cap, "fixed_ro");
        }
        else
        {
            ch->post_fixed_other += 1;
            snprintf(cat_out, cat_cap, "fixed_other");
        }

        // Read vs fetch classification
        if (misc == 'K')
        {
            snprintf(access_out, access_cap, "kernel_rw");
        }
        else if (is_exec && addr == ip)
        {
            snprintf(access_out, access_cap, "fetch");
        }
        else if (is_exec && addr > ip && (addr & 0xfffULL) == 0 && (addr - ip) <= 15ULL)
        {
            snprintf(access_out, access_cap, "fetch_crosspage");
        }
        else if (!is_write)
        {
            snprintf(access_out, access_cap, "data_ro");
        }
        else
        {
            snprintf(access_out, access_cap, "data_rw");
        }

        // Address symbol attribution
        const ElfSym* asym = find_elf_sym(img, addr);
        if (asym)
        {
            snprintf(asym_out, asym_cap, "%s+0x%" PRIx64, asym->name, addr - asym->addr);
        }
        else
        {
            snprintf(asym_out, asym_cap, "%s+0x%" PRIx64, sname, soff);
        }

        // IP symbol attribution
        if (misc == 'K')
        {
            snprintf(isym_out, isym_cap, "%s(%s)", raw_ip_sym, raw_ip_dso);
        }
        else
        {
            const ElfSym* isym = find_elf_sym(img, ip);
            if (isym)
            {
                snprintf(isym_out, isym_cap, "%s+0x%" PRIx64, isym->name, ip - isym->addr);
            }
            else
            {
                snprintf(isym_out, isym_cap, "%s(%s)", raw_ip_sym, raw_ip_dso);
            }
        }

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
        *sec_off_out = 0;
        if (v && strcmp(v->path, "[stack]") == 0)
        {
            uint64_t dist_top = (v->start + v->len) - addr;
            uint64_t pg = (dist_top > 0) ? ((dist_top - 1) / 4096ULL) : 0;
            *sec_off_out = dist_top;
            snprintf(sec_out, sec_cap, "[stack]");
            snprintf(asym_out, asym_cap, "[stack]:pg%" PRIu64, pg);
            snprintf(vma_desc_out, vma_cap, "[stack]:top-0x%" PRIx64 "(pg%" PRIu64 ")", dist_top, pg);
            if (misc == 'K')
            {
                ch->post_var_stack_k += 1;
                snprintf(cat_out, cat_cap, "var_stack_k");
                snprintf(access_out, access_cap, "kernel_rw");
            }
            else
            {
                ch->post_var_stack_u += 1;
                snprintf(cat_out, cat_cap, "var_stack_u");
                snprintf(access_out, access_cap, "data_rw");
            }
        }
        else
        {
            ch->post_var_other += 1;
            snprintf(cat_out, cat_cap, "var_other");
            snprintf(sec_out, sec_cap, "%s", v ? shorten_dso(v->path) : "unmapped");
            if (v)
            {
                *sec_off_out = addr - v->start;
                snprintf(asym_out, asym_cap, "%s+0x%" PRIx64, shorten_dso(v->path), addr - v->start);
                snprintf(vma_desc_out, vma_cap, "%s@+0x%" PRIx64 "(len=0x%" PRIx64 ",%s)",
                         shorten_dso(v->path), addr - v->start, v->len, v->perms);
            }
            else
            {
                snprintf(asym_out, asym_cap, "unmapped");
                snprintf(vma_desc_out, vma_cap, "unmapped");
            }
            if (misc == 'K')
            {
                snprintf(access_out, access_cap, "kernel_rw");
            }
            else if (v && strchr(v->perms, 'x') != NULL && addr == ip)
            {
                snprintf(access_out, access_cap, "fetch");
            }
            else if (v && strchr(v->perms, 'w') == NULL)
            {
                snprintf(access_out, access_cap, "data_ro");
            }
            else
            {
                snprintf(access_out, access_cap, "data_rw");
            }
        }

        if (misc == 'K')
        {
            snprintf(isym_out, isym_cap, "%s(%s)", raw_ip_sym, raw_ip_dso);
        }
        else if (ip < 0x100000000ULL)
        {
            const ElfSym* isym = find_elf_sym(img, ip);
            if (isym)
            {
                snprintf(isym_out, isym_cap, "%s+0x%" PRIx64, isym->name, ip - isym->addr);
            }
            else
            {
                snprintf(isym_out, isym_cap, "%s(%s)", raw_ip_sym, raw_ip_dso);
            }
        }
        else
        {
            snprintf(isym_out, isym_cap, "%s(%s)", raw_ip_sym, raw_ip_dso);
        }
    }
}

typedef struct RunCtx RunCtx;
struct RunCtx
{
    char block[32];
    int pad;
    int count;
    int target_pos;
    char target_file[32];
    const SchedRow* sr;
    int pair_pos;
    int arm_idx; // 0 = t6p, 1 = t6s
    char arm_name[8];
    char copy_name[16];
};

static void process_run(const char* blocks_dir, const char* lists_dir,
                        const ElfImage* img, const RunCtx* rc,
                        FILE* f_runs, FILE* f_children, FILE* f_preexec,
                        FILE* f_target_ev, FILE* f_target_mmap,
                        FILE* f_libc_win)
{
    char list_path[MAX_PATH_LEN];
    snprintf(list_path, sizeof(list_path), "%s/f0-%d", lists_dir, rc->pad);
    char bases[MAX_CHILDREN][64];
    parse_list_file(list_path, rc->count, rc->target_file, rc->target_pos, bases);

    char tag[32];
    snprintf(tag, sizeof(tag), "p%d_r%02d_%s_%d", rc->pad, rc->sr->round, rc->arm_name, rc->pair_pos);

    static ChildRec children[MAX_CHILDREN];
    memset(children, 0, sizeof(children));
    for (int i = 0; i < rc->count; i += 1)
    {
        children[i].idx = i + 1;
        children[i].is_target = (i + 1 == rc->target_pos) ? 1 : 0;
        memcpy(children[i].source_base, bases[i], sizeof(children[i].source_base));
    }

    char path[MAX_PATH_LEN];
    char line[MAX_LINE];

    // 1. Read .out (wait4 per-child counts)
    snprintf(path, sizeof(path), "%s/%s/%s.out", blocks_dir, rc->block, tag);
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
        if (idx != out_rows + 1 || idx > rc->count)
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
    if (out_rows != rc->count)
    {
        die("wrong child count in .out", path);
    }

    // 2. Read .err (VERIFY_START, VERIFY_DONE, RUSAGE)
    snprintf(path, sizeof(path), "%s/%s/%s.err", blocks_dir, rc->block, tag);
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
            if (strcmp(pfx, "00") != 0 || argc_v != 7 || sptrs != 12 || sbytes != 332 || eprocs != rc->count)
            {
                die("VERIFY_START shape mismatch", line);
            }
            if (strlen(binp) != 37)
            {
                die("VERIFY_START bin path length != 37", binp);
            }
            const char* bbase = strrchr(binp, '/');
            if (!bbase || strcmp(bbase + 1, rc->copy_name) != 0)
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
                sp != rc->count || strcmp(sha2, list_sha) != 0)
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

    // 3. Read .stats (perf report -D tail)
    snprintf(path, sizeof(path), "%s/%s/%s.stats", blocks_dir, rc->block, tag);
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

    // 4. Parse .script
    snprintf(path, sizeof(path), "%s/%s/%s.script", blocks_dir, rc->block, tag);
    FILE* fsc = must_open(path, "r");
    int launcher_pid = -1;
    int nforks = 0;
    int nexecs = 0;
    int nexits = 0;
    int seen_first_fork = 0;
    VmaTable launcher_vmas;
    memset(&launcher_vmas, 0, sizeof(launcher_vmas));
    uint64_t launcher_libc_win_mask = 0;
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
            if (sscanf(p_comm_exec, "PERF_RECORD_COMM exec: %63[^:]:%d/%d", cname, &cpid, &ctid) != 3)
            {
                die("bad PERF_RECORD_COMM exec", line);
            }
            if (strcmp(cname, "fault-child") == 0)
            {
                launcher_pid = cpid;
                launcher_vmas.count = 0;
            }
            else if (strcmp(cname, rc->copy_name) == 0)
            {
                int ci = find_child_by_pid(children, nforks, cpid);
                if (ci < 0)
                {
                    die("COMM exec for unknown child pid", line);
                }
                children[ci].execed = 1;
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
            if (sscanf(p_fork, "PERF_RECORD_FORK(%d:%d):(%d:%d)", &cpid, &ctid, &ppid, &ptid) != 4)
            {
                die("bad PERF_RECORD_FORK", line);
            }
            if (ppid == launcher_pid)
            {
                if (nforks >= rc->count)
                {
                    die("too many child forks", path);
                }
                children[nforks].pid = cpid;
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
            if (sscanf(p_exit, "PERF_RECORD_EXIT(%d:%d):(%d:%d)", &cpid, &ctid, &ppid, &ptid) != 4)
            {
                die("bad PERF_RECORD_EXIT", line);
            }
            int ci = find_child_by_pid(children, nforks, cpid);
            if (ci >= 0)
            {
                children[ci].exited = 1;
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
                if (strstr(mpath, "libc.so.6") || strstr(mpath, "ld-linux") ||
                    strstr(mpath, "fault-child") || (strcmp(mpath, "//anon") == 0 && mlen == 0x9000))
                {
                    fprintf(f_target_mmap, "%s\t%d\t%d\t%s\tlauncher\t%d\t0x%" PRIx64 "\t0x%" PRIx64 "\t0x%" PRIx64 "\t%s\t%s\n",
                            rc->block, rc->pad, rc->sr->round, rc->arm_name, mpid, mstart, mlen, mpgoff, perms, shorten_dso(mpath));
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
                        fprintf(f_target_mmap, "%s\t%d\t%d\t%s\ttarget\t%d\t0x%" PRIx64 "\t0x%" PRIx64 "\t0x%" PRIx64 "\t%s\t%s\n",
                                rc->block, rc->pad, rc->sr->round, rc->arm_name, mpid, mstart, mlen, mpgoff, perms, shorten_dso(mpath));
                    }
                }
            }
            continue;
        }

        if (strstr(line, "PERF_RECORD_") != NULL)
        {
            continue;
        }

        char comm[64];
        int spid = 0;
        int stid = 0;
        char misc_s[8];
        char time_s[32];
        long period = 0;
        uint64_t addr = 0;
        char addr_sym[192];
        char addr_dso_tok[256];
        uint64_t ip = 0;
        char ip_sym[192];
        char ip_dso_tok[256];
        int nf = sscanf(line, "%63s %d/%d %7s %31s %ld %" SCNx64 " %191s %255s %" SCNx64 " %191s %255s",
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
            char av_desc[384];
            char iv_desc[384];
            const char* pre_access = "data_rw";
            uint64_t pre_off = 0;
            if (av)
            {
                if (strcmp(av->path, "//anon") == 0)
                {
                    pre_off = (av->start + av->len) - addr;
                    snprintf(av_desc, sizeof(av_desc), "//anon:off=0x%" PRIx64 "/len=0x%" PRIx64 "(top-0x%" PRIx64 ")",
                             addr - av->start, av->len, pre_off);
                }
                else
                {
                    pre_off = (addr - av->start) + av->pgoff;
                    snprintf(av_desc, sizeof(av_desc), "%s+0x%" PRIx64 "(%s)",
                             shorten_dso(av->path), pre_off, av->perms);
                }
                if (misc == 'K')
                {
                    pre_access = "kernel_rw";
                }
                else if (strchr(av->perms, 'x') != NULL && addr == ip)
                {
                    pre_access = "fetch";
                }
                else if (strchr(av->perms, 'w') == NULL)
                {
                    pre_access = "data_ro";
                }
            }
            else
            {
                pre_off = addr_dso_off;
                snprintf(av_desc, sizeof(av_desc), "%s+0x%" PRIx64, addr_dso, addr_dso_off);
                if (misc == 'K')
                {
                    pre_access = "kernel_rw";
                }
                else if (addr == ip)
                {
                    pre_access = "fetch";
                }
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

            fprintf(f_preexec, "%s\t%d\t%d\t%s\t%d\t%d\t%d\t%s\t%d\t%d\t%c\t%s\t%" PRIx64 "\t%" PRIx64 "\t%s\t%s\t%s\n",
                    rc->block, rc->pad, rc->sr->round, rc->arm_name, rc->sr->copy_idx,
                    ch->idx, ch->is_target, ch->source_base, ch->pid, seq, misc, pre_access,
                    addr, ip, av_desc, iv_desc, ip_sym);

            if (ch->is_target)
            {
                fprintf(f_target_ev, "%s\t%d\t%d\t%s\t%d\t%d\t%d\tP\t%c\t%s\tpre_exec\t%s\t%" PRIx64 "\t%" PRIx64 "\t%" PRIx64 "\t%" PRIx64 "\t%s\t%" PRIx64 "\t%s\t%s\t%s\n",
                        rc->block, rc->pad, rc->sr->round, rc->arm_name, rc->sr->copy_idx,
                        ch->idx, seq, misc, pre_access, av ? shorten_dso(av->path) : addr_dso,
                        addr, addr & ~UINT64_C(4095), addr & ~UINT64_C(65535), pre_off,
                        av_desc, ip, iv_desc, ip_sym, av_desc);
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
            char access_k[24];
            char cat[32];
            char sec[48];
            uint64_t sec_off = 0;
            char asym[384];
            char isym[384];
            char vdesc[384];
            classify_post_fault(img, &ch->vmas, misc, addr, ip, ch,
                                access_k, sizeof(access_k),
                                cat, sizeof(cat), sec, sizeof(sec),
                                &sec_off, asym, sizeof(asym),
                                isym, sizeof(isym), ip_sym, ip_dso,
                                vdesc, sizeof(vdesc));

            if (ch->is_target)
            {
                fprintf(f_target_ev, "%s\t%d\t%d\t%s\t%d\t%d\t%d\tE\t%c\t%s\t%s\t%s\t%" PRIx64 "\t%" PRIx64 "\t%" PRIx64 "\t%" PRIx64 "\t%s\t%" PRIx64 "\t%s\t%s\t%s\n",
                        rc->block, rc->pad, rc->sr->round, rc->arm_name, rc->sr->copy_idx,
                        ch->idx, seq, misc, access_k, cat, sec,
                        addr, addr & ~UINT64_C(4095), addr & ~UINT64_C(65535), sec_off,
                        asym, ip, ip_dso, isym, vdesc);
            }
        }
    }
    fclose(fsc);

    if (launcher_pid <= 0 || nforks != rc->count || nexecs != rc->count || nexits != rc->count)
    {
        die("fork/exec/exit count mismatch", path);
    }

    fprintf(f_runs, "%s\t%d\t%d\t%d\t%d\t%d\t%d\t%s\t%d\t%s\t%d\t%s\t%llu\t%d\t%d\t%s\t%s\t%d\t%ld\t%ld\t%ld\t%ld\t%ld\t%ld\t%d\t%d\t%d\t%ld\n",
            rc->block, rc->pad, rc->sr->wave, rc->sr->round, rc->sr->cycle, rc->sr->row,
            rc->sr->rot, rc->sr->rel_order, rc->pair_pos, rc->arm_name, rc->sr->copy_idx,
            rc->copy_name, copy_ino, rc->count, rc->target_pos, rc->target_file,
            list_sha, launcher_pid,
            self_minflt, self_majflt, child_minflt_ru, child_majflt_ru,
            perf_lost, perf_lost_samples, nforks, nexecs, nexits, perf_total_samples);

    int hit_0e = (launcher_libc_win_mask & (1ULL << 14)) ? 1 : 0;
    int hit_10 = (launcher_libc_win_mask & (1ULL << 16)) ? 1 : 0;
    int hit_11 = (launcher_libc_win_mask & (1ULL << 17)) ? 1 : 0;
    int hit_12 = (launcher_libc_win_mask & (1ULL << 18)) ? 1 : 0;
    fprintf(f_libc_win, "%s\t%d\t%d\t%s\t%d\t0x%016" PRIx64 "\t%d\t%d\t%d\t%d\n",
            rc->block, rc->pad, rc->sr->round, rc->arm_name, launcher_pid,
            launcher_libc_win_mask, hit_0e, hit_10, hit_11, hit_12);

    for (int i = 0; i < rc->count; i += 1)
    {
        const ChildRec* ch = &children[i];
        long delta = ch->wait4_minflt - ch->perf_total;
        fprintf(f_children, "%s\t%d\t%d\t%s\t%d\t%s\t%d\t%s\t%d\t%d\t%s\t%d\t%ld\t%ld\t%lld\t%d\t%ld\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\n",
                rc->block, rc->pad, rc->sr->round, rc->sr->rel_order, rc->pair_pos,
                rc->arm_name, rc->sr->copy_idx, rc->copy_name,
                ch->idx, ch->is_target, ch->source_base, ch->pid,
                ch->wait4_minflt, ch->wait4_majflt, ch->obj_bytes,
                ch->perf_total, delta,
                ch->pre_total, ch->pre_user, ch->pre_kernel,
                ch->post_total, ch->post_user, ch->post_kernel,
                ch->post_fixed_text, ch->post_fixed_ro, ch->post_fixed_data,
                ch->post_fixed_bss, ch->post_fixed_other,
                ch->post_var_stack_u, ch->post_var_stack_k, ch->post_var_other);
    }
}

int main(int argc, char** argv)
{
    if (argc != 6)
    {
        fprintf(stderr, "usage: extract_trace BLOCKS_DIR LISTS_DIR ELF_DIR PINS_DIR OUT_RECORDS_DIR\n");
        return 2;
    }
    const char* blocks_dir = argv[1];
    const char* lists_dir = argv[2];
    const char* elf_dir = argv[3];
    const char* pins_dir = argv[4];
    const char* out_dir = argv[5];

    SchedRow sched[MAX_ROUNDS];
    load_schedule(pins_dir, sched);

    static const int pads[2] = { 0, 1056 };
    static const int counts[2] = { 23, 29 };
    static const int tpos[2] = { 4, 21 };
    static const char* const tfiles[2] = { "00068.c", "00181.c" };
    static const char* const arms[2] = { "t6p", "t6s" };

    static ElfImage imgs[2][2]; // [pad_idx][arm_idx]
    for (int p = 0; p < 2; p += 1)
    {
        for (int a = 0; a < 2; a += 1)
        {
            load_elf_image(&imgs[p][a], elf_dir, arms[a], a, pads[p]);
        }
    }

    char path[MAX_PATH_LEN];
    snprintf(path, sizeof(path), "%s/runs.tsv", out_dir);
    FILE* f_runs = must_open(path, "w");
    fprintf(f_runs, "block\tpad\twave\tround\tcycle\trow\trot\trel_order\tpair_pos\tarm\tcopy_idx\tcopy_name\tcopy_ino\tcount\ttarget_idx\ttarget_file\tlist_sha256\tlauncher_pid\tself_minflt\tself_majflt\tchild_minflt_sum\tchild_majflt_sum\tperf_lost\tperf_lost_samples\tperf_forks\tperf_execs\tperf_exits\tperf_samples\n");

    snprintf(path, sizeof(path), "%s/launcher-libc-windows.tsv", out_dir);
    FILE* f_libc_win = must_open(path, "w");
    fprintf(f_libc_win, "block\tpad\tround\tarm\tlauncher_pid\tlibc_win_mask\thit_0e0000\thit_100000\thit_110000\thit_120000\n");

    for (int p = 0; p < 2; p += 1)
    {
        int pad = pads[p];
        snprintf(path, sizeof(path), "%s/children-p%d.tsv", out_dir, pad);
        FILE* f_ch = must_open(path, "w");
        fprintf(f_ch, "block\tpad\tround\trel_order\tpair_pos\tarm\tcopy_idx\tcopy_name\tchild_idx\tis_target\tsource_base\tchild_pid\twait4_minflt\twait4_majflt\tobj_bytes\tperf_total\twait4_minus_perf\tpre_total\tpre_user\tpre_kernel\tpost_total\tpost_user\tpost_kernel\tpost_fixed_text\tpost_fixed_ro\tpost_fixed_data\tpost_fixed_bss\tpost_fixed_other\tpost_var_stack_u\tpost_var_stack_k\tpost_var_other\n");

        snprintf(path, sizeof(path), "%s/preexec-p%d.tsv", out_dir, pad);
        FILE* f_pre = must_open(path, "w");
        fprintf(f_pre, "block\tpad\tround\tarm\tcopy_idx\tchild_idx\tis_target\tsource_base\tchild_pid\tseq\tmisc\taccess_kind\taddr\tip\taddr_vma\tip_vma\tip_sym\n");

        snprintf(path, sizeof(path), "%s/target-mmaps-p%d.tsv", out_dir, pad);
        FILE* f_mm = must_open(path, "w");
        fprintf(f_mm, "block\tpad\tround\tarm\trole\tpid\tstart\tlen\tpgoff\tperms\tpath\n");

        FILE* f_tev[2];
        for (int half = 0; half < 2; half += 1)
        {
            snprintf(path, sizeof(path), "%s/target-events-p%d-w%s.tsv", out_dir, pad, half == 0 ? "03" : "46");
            f_tev[half] = must_open(path, "w");
            fprintf(f_tev[half], "block\tpad\tround\tarm\tcopy_idx\tchild_idx\tseq\tphase\tmisc\taccess_kind\tcategory\tsection\taddr\tpage\twindow\tsec_off\taddr_sym\tip\tip_dso\tip_sym\taddr_vma\n");
        }

        for (int r = 0; r < MAX_ROUNDS; r += 1)
        {
            const SchedRow* sr = &sched[r];
            for (int ppos = 0; ppos < 2; ppos += 1)
            {
                const char* aname = (ppos == 0) ? sr->first_arm : sr->second_arm;
                const char* cname = (ppos == 0) ? sr->first_copy : sr->second_copy;
                int aidx = (strcmp(aname, "t6p") == 0) ? 0 : 1;

                RunCtx rc;
                memset(&rc, 0, sizeof(rc));
                snprintf(rc.block, sizeof(rc.block), "cyc%d", sr->cycle);
                rc.pad = pad;
                rc.count = counts[p];
                rc.target_pos = tpos[p];
                snprintf(rc.target_file, sizeof(rc.target_file), "%s", tfiles[p]);
                rc.sr = sr;
                rc.pair_pos = ppos;
                rc.arm_idx = aidx;
                snprintf(rc.arm_name, sizeof(rc.arm_name), "%s", aname);
                snprintf(rc.copy_name, sizeof(rc.copy_name), "%s", cname);

                process_run(blocks_dir, lists_dir, &imgs[p][aidx], &rc,
                            f_runs, f_ch, f_pre, f_tev[sr->cycle < 4 ? 0 : 1], f_mm, f_libc_win);
            }
        }

        fclose(f_ch);
        fclose(f_pre);
        fclose(f_mm);
        fclose(f_tev[0]);
        fclose(f_tev[1]);
    }

    fclose(f_runs);
    fclose(f_libc_win);
    printf("EXTRACT_OK runs=112 children=2912\n");
    return 0;
}
