#define _GNU_SOURCE
#include <dirent.h>
#include <errno.h>
#include <limits.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#ifndef PATH_MAX
#define PATH_MAX 4096
#endif

typedef struct StrPool
{
    char** items;
    uint32_t count;
    uint32_t cap;
    uint32_t* buckets;
    uint32_t mask;
} StrPool;

static uint64_t fnv1a_str(const char* s)
{
    uint64_t h = 14695981039346656037ull;
    for (const unsigned char* p = (const unsigned char*)s; *p != 0u; p += 1)
    {
        h ^= (uint64_t)*p;
        h *= 1099511628211ull;
    }
    return h;
}

static void pool_init(StrPool* p, uint32_t init_cap)
{
    memset(p, 0, sizeof(*p));
    uint32_t bcap = 1024u;
    while (bcap < init_cap * 2u) bcap <<= 1u;
    p->cap = init_cap;
    p->items = calloc(p->cap, sizeof(char*));
    p->buckets = malloc(bcap * sizeof(uint32_t));
    memset(p->buckets, 0xff, bcap * sizeof(uint32_t));
    p->mask = bcap - 1u;
}

static void pool_rehash(StrPool* p, uint32_t new_bcap)
{
    uint32_t* nb = malloc(new_bcap * sizeof(uint32_t));
    memset(nb, 0xff, new_bcap * sizeof(uint32_t));
    uint32_t nmask = new_bcap - 1u;
    for (uint32_t i = 0u; i < p->count; i += 1u)
    {
        uint32_t slot = (uint32_t)fnv1a_str(p->items[i]) & nmask;
        while (nb[slot] != UINT32_MAX) slot = (slot + 1u) & nmask;
        nb[slot] = i;
    }
    free(p->buckets);
    p->buckets = nb;
    p->mask = nmask;
}

static uint32_t pool_intern(StrPool* p, const char* s)
{
    if ((p->count + 1u) * 2u > (p->mask + 1u))
    {
        pool_rehash(p, (p->mask + 1u) * 2u);
    }
    uint32_t slot = (uint32_t)fnv1a_str(s) & p->mask;
    uint32_t idx = UINT32_MAX;
    while (p->buckets[slot] != UINT32_MAX)
    {
        uint32_t id = p->buckets[slot];
        if (strcmp(p->items[id], s) == 0)
        {
            idx = id;
            break;
        }
        slot = (slot + 1u) & p->mask;
    }
    if (idx == UINT32_MAX)
    {
        if (p->count == p->cap)
        {
            p->cap = p->cap ? p->cap * 2u : 256u;
            p->items = realloc(p->items, p->cap * sizeof(char*));
        }
        idx = p->count++;
        p->items[idx] = strdup(s);
        p->buckets[slot] = idx;
    }
    return idx;
}

typedef struct TuRec
{
    char* depfile_name;
    uint32_t main_file_id;
    uint32_t* dep_ids;
    uint32_t dep_count;
    uint32_t dep_cap;
} TuRec;

typedef struct DepRow
{
    uint32_t file_id;
    uint32_t tu_count;
    bool is_header;
    bool is_main_tu;
    uint64_t bytes;
} DepRow;

static int cmp_str_ptr(const void* a, const void* b)
{
    const char* sa = *(const char* const*)a;
    const char* sb = *(const char* const*)b;
    return strcmp(sa, sb);
}

static int cmp_u32(const void* a, const void* b)
{
    uint32_t va = *(const uint32_t*)a;
    uint32_t vb = *(const uint32_t*)b;
    return (va < vb) ? -1 : (va > vb ? 1 : 0);
}

static int cmp_dep_row_desc(const void* a, const void* b)
{
    const DepRow* da = (const DepRow*)a;
    const DepRow* db = (const DepRow*)b;
    int r = 0;
    if (da->tu_count != db->tu_count) r = (da->tu_count > db->tu_count) ? -1 : 1;
    else if (da->file_id != db->file_id) r = (da->file_id < db->file_id) ? -1 : 1;
    return r;
}

static bool has_suffix(const char* s, const char* suf)
{
    size_t ls = strlen(s);
    size_t lf = strlen(suf);
    return (ls >= lf && strcmp(s + ls - lf, suf) == 0);
}

static void parent_dir(const char* path, char* out, size_t cap)
{
    const char* sl = strrchr(path, '/');
    if (sl == NULL)
    {
        snprintf(out, cap, ".");
    }
    else if (sl == path)
    {
        snprintf(out, cap, "/");
    }
    else
    {
        size_t n = (size_t)(sl - path);
        if (n >= cap) n = cap - 1u;
        memcpy(out, path, n);
        out[n] = '\0';
    }
}

static bool canonicalize_path(const char* base_dir, const char* raw, char* out, size_t cap)
{
    char joined[PATH_MAX * 2];
    if (raw[0] == '/' || base_dir == NULL || base_dir[0] == '\0')
    {
        snprintf(joined, sizeof(joined), "%s", raw);
    }
    else
    {
        snprintf(joined, sizeof(joined), "%s/%s", base_dir, raw);
    }
    char resolved[PATH_MAX];
    bool ok = false;
    if (realpath(joined, resolved) != NULL)
    {
        snprintf(out, cap, "%s", resolved);
        ok = true;
    }
    else
    {
        snprintf(out, cap, "%s", joined);
        ok = false;
    }
    return ok;
}

static void parse_depfile(const char* dep_path, const char* base_dir, StrPool* files, StrPool* dirs, TuRec* tu)
{
    FILE* f = fopen(dep_path, "rb");
    if (f == NULL)
    {
        fprintf(stderr, "dep_graph: cannot open %s: %s\n", dep_path, strerror(errno));
        return;
    }
    fseek(f, 0, SEEK_END);
    long fsz = ftell(f);
    fseek(f, 0, SEEK_SET);
    if (fsz <= 0)
    {
        fclose(f);
        return;
    }
    char* buf = malloc((size_t)fsz + 1u);
    size_t nr = fread(buf, 1u, (size_t)fsz, f);
    buf[nr] = '\0';
    fclose(f);

    /* Find first unescaped ':' terminating target list */
    size_t i = 0u;
    while (i < nr)
    {
        if (buf[i] == '\\' && i + 1u < nr)
        {
            i += 2u;
            continue;
        }
        if (buf[i] == ':')
        {
            i += 1u;
            break;
        }
        i += 1u;
    }

    char tok[PATH_MAX];
    bool first_dep = true;
    while (i < nr)
    {
        /* Stop at second rule (e.g., -MP phony targets) */
        while (i < nr && (buf[i] == ' ' || buf[i] == '\t' || buf[i] == '\r')) i += 1u;
        if (i < nr && buf[i] == '\\' && i + 1u < nr && (buf[i + 1u] == '\n' || buf[i + 1u] == '\r'))
        {
            i += 2u;
            if (i < nr && buf[i - 1u] == '\r' && buf[i] == '\n') i += 1u;
            continue;
        }
        if (i < nr && buf[i] == '\n')
        {
            break;
        }
        if (i >= nr) break;

        size_t tlen = 0u;
        while (i < nr)
        {
            char c = buf[i];
            if (c == ' ' || c == '\t' || c == '\n' || c == '\r') break;
            if (c == '\\' && i + 1u < nr)
            {
                char nx = buf[i + 1u];
                if (nx == '\n' || nx == '\r') break;
                if (nx == ' ' || nx == '#' || nx == '\\' || nx == ':')
                {
                    if (tlen + 1u < sizeof(tok)) tok[tlen++] = nx;
                    i += 2u;
                    continue;
                }
            }
            if (c == '$' && i + 1u < nr && buf[i + 1u] == '$')
            {
                if (tlen + 1u < sizeof(tok)) tok[tlen++] = '$';
                i += 2u;
                continue;
            }
            if (tlen + 1u < sizeof(tok)) tok[tlen++] = c;
            i += 1u;
        }
        tok[tlen] = '\0';
        if (tlen > 0u)
        {
            char canon[PATH_MAX];
            canonicalize_path(base_dir, tok, canon, sizeof(canon));
            uint32_t fid = pool_intern(files, canon);
            char dpath[PATH_MAX];
            parent_dir(canon, dpath, sizeof(dpath));
            (void)pool_intern(dirs, dpath);

            if (first_dep)
            {
                tu->main_file_id = fid;
                first_dep = false;
            }
            /* Dedup within TU */
            bool dup = false;
            for (uint32_t k = 0u; k < tu->dep_count; k += 1u)
            {
                if (tu->dep_ids[k] == fid)
                {
                    dup = true;
                    break;
                }
            }
            if (!dup)
            {
                if (tu->dep_count == tu->dep_cap)
                {
                    tu->dep_cap = tu->dep_cap ? tu->dep_cap * 2u : 64u;
                    tu->dep_ids = realloc(tu->dep_ids, tu->dep_cap * sizeof(uint32_t));
                }
                tu->dep_ids[tu->dep_count++] = fid;
            }
        }
    }
    free(buf);
}

static double pct_u32(const uint32_t* sorted, uint32_t n, double p)
{
    double r = 0.0;
    if (n > 0u)
    {
        double pos = (p / 100.0) * (double)(n - 1u);
        uint32_t lo = (uint32_t)pos;
        uint32_t hi = (lo + 1u < n) ? (lo + 1u) : lo;
        double frac = pos - (double)lo;
        r = (double)sorted[lo] * (1.0 - frac) + (double)sorted[hi] * frac;
    }
    return r;
}

int main(int argc, char** argv)
{
    int rc = 0;
    if (argc < 5)
    {
        fprintf(stderr, "usage: dep_graph LABEL DEP_DIR BASE_DIR_OR_DASH OUT_PREFIX\n");
        rc = 2;
    }
    else
    {
        const char* label = argv[1];
        const char* dep_dir = argv[2];
        const char* base_dir = (strcmp(argv[3], "-") == 0) ? NULL : argv[3];
        const char* out_prefix = argv[4];

        DIR* d = opendir(dep_dir);
        if (d == NULL)
        {
            fprintf(stderr, "dep_graph: opendir(%s) failed: %s\n", dep_dir, strerror(errno));
            rc = 1;
        }
        else
        {
            char** dnames = NULL;
            uint32_t dcount = 0u;
            uint32_t dcap = 0u;
            struct dirent* de = NULL;
            while ((de = readdir(d)) != NULL)
            {
                if (has_suffix(de->d_name, ".d"))
                {
                    if (dcount == dcap)
                    {
                        dcap = dcap ? dcap * 2u : 64u;
                        dnames = realloc(dnames, dcap * sizeof(char*));
                    }
                    dnames[dcount++] = strdup(de->d_name);
                }
            }
            closedir(d);
            qsort(dnames, dcount, sizeof(char*), cmp_str_ptr);

            StrPool files;
            StrPool dirs;
            pool_init(&files, 2048u);
            pool_init(&dirs, 256u);

            TuRec* tus = calloc(dcount, sizeof(TuRec));
            uint64_t total_edges = 0u;
            uint64_t total_hdr_edges = 0u;
            for (uint32_t i = 0u; i < dcount; i += 1u)
            {
                char full[PATH_MAX];
                snprintf(full, sizeof(full), "%s/%s", dep_dir, dnames[i]);
                tus[i].depfile_name = dnames[i];
                tus[i].main_file_id = UINT32_MAX;
                parse_depfile(full, base_dir, &files, &dirs, &tus[i]);
                total_edges += tus[i].dep_count;
                if (tus[i].dep_count > 0u) total_hdr_edges += (tus[i].dep_count - 1u);
            }

            /* Mark main TU files and count reverse-dep fan-out */
            bool* is_main = calloc(files.count, sizeof(bool));
            uint32_t* fanout = calloc(files.count, sizeof(uint32_t));
            for (uint32_t i = 0u; i < dcount; i += 1u)
            {
                if (tus[i].main_file_id < files.count) is_main[tus[i].main_file_id] = true;
                for (uint32_t k = 0u; k < tus[i].dep_count; k += 1u)
                {
                    fanout[tus[i].dep_ids[k]] += 1u;
                }
            }

            /* Write unique canonical dirs (sorted) */
            char dirs_path[PATH_MAX];
            snprintf(dirs_path, sizeof(dirs_path), "%s_dirs.txt", out_prefix);
            char** sorted_dirs = malloc(dirs.count * sizeof(char*));
            for (uint32_t i = 0u; i < dirs.count; i += 1u) sorted_dirs[i] = dirs.items[i];
            qsort(sorted_dirs, dirs.count, sizeof(char*), cmp_str_ptr);
            FILE* fd_out = fopen(dirs_path, "w");
            if (fd_out != NULL)
            {
                for (uint32_t i = 0u; i < dirs.count; i += 1u) fprintf(fd_out, "%s\n", sorted_dirs[i]);
                fclose(fd_out);
            }
            free(sorted_dirs);

            /* Write per-TU file lists (for Part B statx & Part C lookup) */
            char tu_path[PATH_MAX];
            snprintf(tu_path, sizeof(tu_path), "%s_tus.tsv", out_prefix);
            FILE* ft_out = fopen(tu_path, "w");
            if (ft_out != NULL)
            {
                fprintf(ft_out, "tu_idx\tdepfile\tmain_file\tdep_count\thdr_count\ttotal_input_bytes\n");
                for (uint32_t i = 0u; i < dcount; i += 1u)
                {
                    uint64_t bytes = 0u;
                    for (uint32_t k = 0u; k < tus[i].dep_count; k += 1u)
                    {
                        struct stat st;
                        if (stat(files.items[tus[i].dep_ids[k]], &st) == 0) bytes += (uint64_t)st.st_size;
                    }
                    const char* mf = (tus[i].main_file_id < files.count) ? files.items[tus[i].main_file_id] : "-";
                    fprintf(ft_out, "%u\t%s\t%s\t%u\t%u\t%llu\n",
                            i, tus[i].depfile_name, mf, tus[i].dep_count,
                            tus[i].dep_count > 0u ? tus[i].dep_count - 1u : 0u,
                            (unsigned long long)bytes);
                }
                fclose(ft_out);
            }

            /* Collect fan-out stats for:
             * (1) all non-main included files (includes .h + unity .c fragments)
             * (2) strict .h files only (excluding main .c and unity .c fragments)
             */
            DepRow* rows = calloc(files.count, sizeof(DepRow));
            uint32_t* inc_fo = malloc((files.count + 1u) * sizeof(uint32_t));
            uint32_t inc_n = 0u;
            uint32_t* h_fo = malloc((files.count + 1u) * sizeof(uint32_t));
            uint32_t h_n = 0u;
            uint64_t inc_sum = 0u;
            uint64_t h_sum = 0u;

            for (uint32_t f = 0u; f < files.count; f += 1u)
            {
                struct stat st;
                uint64_t sz = (stat(files.items[f], &st) == 0) ? (uint64_t)st.st_size : 0u;
                bool is_h = has_suffix(files.items[f], ".h");
                rows[f].file_id = f;
                rows[f].tu_count = fanout[f];
                rows[f].is_header = is_h;
                rows[f].is_main_tu = is_main[f];
                rows[f].bytes = sz;
                if (!is_main[f])
                {
                    inc_fo[inc_n++] = fanout[f];
                    inc_sum += fanout[f];
                }
                if (is_h)
                {
                    h_fo[h_n++] = fanout[f];
                    h_sum += fanout[f];
                }
            }
            qsort(inc_fo, inc_n, sizeof(uint32_t), cmp_u32);
            qsort(h_fo, h_n, sizeof(uint32_t), cmp_u32);
            qsort(rows, files.count, sizeof(DepRow), cmp_dep_row_desc);

            /* Write reverse-dep fan-out TSV */
            char fo_path[PATH_MAX];
            snprintf(fo_path, sizeof(fo_path), "%s_fanout.tsv", out_prefix);
            FILE* ffo = fopen(fo_path, "w");
            if (ffo != NULL)
            {
                fprintf(ffo, "rank\ttu_count\tshare_pct\tis_h\tis_main\tbytes\tpath\n");
                uint32_t rk = 0u;
                for (uint32_t i = 0u; i < files.count; i += 1u)
                {
                    if (rows[i].is_main_tu && !rows[i].is_header) continue;
                    rk += 1u;
                    double pct = dcount ? (100.0 * (double)rows[i].tu_count / (double)dcount) : 0.0;
                    fprintf(ffo, "%u\t%u\t%.2f\t%d\t%d\t%llu\t%s\n",
                            rk, rows[i].tu_count, pct, rows[i].is_header ? 1 : 0, rows[i].is_main_tu ? 1 : 0,
                            (unsigned long long)rows[i].bytes, files.items[rows[i].file_id]);
                }
                fclose(ffo);
            }

            /* Write full canonical file list per target (when <= 5 TUs, useful for Part B statx!) */
            if (dcount <= 35u)
            {
                for (uint32_t i = 0u; i < dcount; i += 1u)
                {
                    char base[256];
                    snprintf(base, sizeof(base), "%s", tus[i].depfile_name);
                    size_t bl = strlen(base);
                    if (bl >= 2u) base[bl - 2u] = '\0';
                    char flp[PATH_MAX];
                    snprintf(flp, sizeof(flp), "%s_tu_%s_deps.txt", out_prefix, base);
                    FILE* fl = fopen(flp, "w");
                    if (fl != NULL)
                    {
                        for (uint32_t k = 0u; k < tus[i].dep_count; k += 1u)
                        {
                            fprintf(fl, "%s\n", files.items[tus[i].dep_ids[k]]);
                        }
                        fclose(fl);
                    }
                }
            }

            /* Also emit reverse-dep TU index list for top 20 headers (useful for Part C real rebuilds!) */
            char rdep_path[PATH_MAX];
            snprintf(rdep_path, sizeof(rdep_path), "%s_top_rdeps.tsv", out_prefix);
            FILE* fr = fopen(rdep_path, "w");
            if (fr != NULL)
            {
                fprintf(fr, "header_path\ttu_count\ttu_files_csv\n");
                uint32_t emitted = 0u;
                for (uint32_t i = 0u; i < files.count && emitted < 25u; i += 1u)
                {
                    if (!rows[i].is_header) continue;
                    uint32_t fid = rows[i].file_id;
                    fprintf(fr, "%s\t%u\t", files.items[fid], rows[i].tu_count);
                    bool first = true;
                    for (uint32_t t = 0u; t < dcount; t += 1u)
                    {
                        for (uint32_t k = 0u; k < tus[t].dep_count; k += 1u)
                        {
                            if (tus[t].dep_ids[k] == fid)
                            {
                                if (!first) fputc(',', fr);
                                fprintf(fr, "%s", files.items[tus[t].main_file_id]);
                                first = false;
                                break;
                            }
                        }
                    }
                    fputc('\n', fr);
                    emitted += 1u;
                }
                fclose(fr);
            }

            printf("SUMMARY\t%s\ttus=%u\tuniq_files=%u\tuniq_dirs=%u\ttotal_edges=%llu\thdr_edges=%llu\tuniq_inc=%u\tuniq_h=%u\t"
                   "h_p50=%.1f\th_p75=%.1f\th_p90=%.1f\th_p95=%.1f\th_p99=%.1f\th_max=%u\th_mean=%.2f\t"
                   "inc_p50=%.1f\tinc_p95=%.1f\tinc_max=%u\tinc_mean=%.2f\n",
                   label, dcount, files.count, dirs.count, (unsigned long long)total_edges,
                   (unsigned long long)total_hdr_edges, inc_n, h_n,
                   pct_u32(h_fo, h_n, 50.0), pct_u32(h_fo, h_n, 75.0), pct_u32(h_fo, h_n, 90.0),
                   pct_u32(h_fo, h_n, 95.0), pct_u32(h_fo, h_n, 99.0),
                   h_n ? h_fo[h_n - 1u] : 0u, h_n ? ((double)h_sum / (double)h_n) : 0.0,
                   pct_u32(inc_fo, inc_n, 50.0), pct_u32(inc_fo, inc_n, 95.0),
                   inc_n ? inc_fo[inc_n - 1u] : 0u, inc_n ? ((double)inc_sum / (double)inc_n) : 0.0);

            free(h_fo);
            free(inc_fo);
            free(rows);
            free(fanout);
            free(is_main);
            for (uint32_t i = 0u; i < dcount; i += 1u)
            {
                free(tus[i].dep_ids);
                free(dnames[i]);
            }
            free(tus);
            free(dnames);
            for (uint32_t i = 0u; i < files.count; i += 1u) free(files.items[i]);
            free(files.items);
            free(files.buckets);
            for (uint32_t i = 0u; i < dirs.count; i += 1u) free(dirs.items[i]);
            free(dirs.items);
            free(dirs.buckets);
        }
    }
    return rc;
}
