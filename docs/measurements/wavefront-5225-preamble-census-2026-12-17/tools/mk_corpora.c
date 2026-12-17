// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Generate exact canonical corpus file lists matching tools/wavefront/wf_gates.c.
#include <dirent.h>
#include <limits.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

static int cmp_strptr(const void* a, const void* b)
{
    const char* const sa = *(const char* const*)a;
    const char* const sb = *(const char* const*)b;
    return strcmp(sa, sb);
}

static uint32_t collect_musl(const char* corpus, char** out, uint32_t max_out)
{
    uint32_t result = 0u;
    char src_dir[PATH_MAX];
    snprintf(src_dir, sizeof(src_dir), "%s/libc/musl/src", corpus);
    DIR* const root = opendir(src_dir);
    if (root != NULL)
    {
        char* subdirs[256];
        uint32_t nsub = 0u;
        struct dirent* de = NULL;
        while ((de = readdir(root)) != NULL)
        {
            if (de->d_name[0] == '.')
            {
                continue;
            }
            char full[PATH_MAX];
            snprintf(full, sizeof(full), "%s/%s", src_dir, de->d_name);
            struct stat st;
            if (stat(full, &st) == 0 && S_ISDIR(st.st_mode) && nsub < 256u)
            {
                subdirs[nsub++] = strdup(de->d_name);
            }
        }
        closedir(root);
        qsort(subdirs, nsub, sizeof(char*), cmp_strptr);

        char* seen[2048];
        uint32_t nseen = 0u;
        uint32_t cnt = 0u;
        for (uint32_t pass = 0u; pass < 2u; pass += 1u)
        {
            for (uint32_t si = 0u; si < nsub; si += 1u)
            {
                char dir[PATH_MAX];
                if (pass == 0u)
                {
                    snprintf(dir, sizeof(dir), "%s/%s/x86_64", src_dir, subdirs[si]);
                }
                else
                {
                    snprintf(dir, sizeof(dir), "%s/%s", src_dir, subdirs[si]);
                }
                DIR* const sd = opendir(dir);
                if (sd == NULL)
                {
                    continue;
                }
                char* local[512];
                uint32_t nloc = 0u;
                while ((de = readdir(sd)) != NULL)
                {
                    const size_t n = strlen(de->d_name);
                    if (n > 2u && strcmp(de->d_name + n - 2u, ".c") == 0 && nloc < 512u)
                    {
                        local[nloc++] = strdup(de->d_name);
                    }
                }
                closedir(sd);
                qsort(local, nloc, sizeof(char*), cmp_strptr);
                for (uint32_t li = 0u; li < nloc; li += 1u)
                {
                    bool dup = false;
                    for (uint32_t k = 0u; k < nseen; k += 1u)
                    {
                        if (strcmp(seen[k], local[li]) == 0)
                        {
                            dup = true;
                            break;
                        }
                    }
                    if (!dup && cnt < max_out && nseen < 2048u)
                    {
                        seen[nseen++] = strdup(local[li]);
                        char full[PATH_MAX];
                        snprintf(full, sizeof(full), "%s/%s", dir, local[li]);
                        out[cnt++] = strdup(full);
                    }
                    free(local[li]);
                }
            }
        }
        for (uint32_t i = 0u; i < nsub; i += 1u)
        {
            free(subdirs[i]);
        }
        for (uint32_t i = 0u; i < nseen; i += 1u)
        {
            free(seen[i]);
        }
        result = cnt;
    }
    return result;
}

static uint32_t collect_dir_c(const char* dir_path, const char* exclude_name, char** out, uint32_t max_out)
{
    uint32_t cnt = 0u;
    DIR* const d = opendir(dir_path);
    if (d != NULL)
    {
        struct dirent* de = NULL;
        while ((de = readdir(d)) != NULL)
        {
            const size_t n = strlen(de->d_name);
            if (n > 2u && strcmp(de->d_name + n - 2u, ".c") == 0)
            {
                if (exclude_name != NULL && strcmp(de->d_name, exclude_name) == 0)
                {
                    continue;
                }
                if (cnt < max_out)
                {
                    char full[PATH_MAX];
                    snprintf(full, sizeof(full), "%s/%s", dir_path, de->d_name);
                    out[cnt++] = strdup(full);
                }
            }
        }
        closedir(d);
        qsort(out, cnt, sizeof(char*), cmp_strptr);
    }
    return cnt;
}

static bool write_list(const char* path, char** items, uint32_t cnt, uint64_t* out_bytes)
{
    bool ok = false;
    FILE* const f = fopen(path, "wb");
    uint64_t total_bytes = 0u;
    if (f != NULL)
    {
        for (uint32_t i = 0u; i < cnt; i += 1u)
        {
            fprintf(f, "%s\n", items[i]);
            struct stat st;
            if (stat(items[i], &st) == 0 && st.st_size > 0)
            {
                total_bytes += (uint64_t)st.st_size;
            }
        }
        ok = (fclose(f) == 0);
    }
    if (out_bytes != NULL)
    {
        *out_bytes = total_bytes;
    }
    return ok;
}

int main(int argc, char** argv)
{
    int rc = 1;
    if (argc == 5)
    {
        const char* const musl_corpus = argv[1];
        const char* const lua_dir = argv[2];
        const char* const ctest_dir = argv[3];
        const char* const out_dir = argv[4];
        char* files[2048];

        const uint32_t nm = collect_musl(musl_corpus, files, 2048u);
        char p[PATH_MAX];
        uint64_t bm = 0u;
        snprintf(p, sizeof(p), "%s/musl1336.list", out_dir);
        const bool okm = write_list(p, files, nm, &bm);
        for (uint32_t i = 0u; i < nm; i += 1u)
        {
            free(files[i]);
        }

        const uint32_t nl = collect_dir_c(lua_dir, "luac.c", files, 2048u);
        uint64_t bl = 0u;
        snprintf(p, sizeof(p), "%s/lua33.list", out_dir);
        const bool okl = write_list(p, files, nl, &bl);
        for (uint32_t i = 0u; i < nl; i += 1u)
        {
            free(files[i]);
        }

        const uint32_t nc = collect_dir_c(ctest_dir, NULL, files, 2048u);
        uint64_t bc = 0u;
        snprintf(p, sizeof(p), "%s/ctest220.list", out_dir);
        const bool okc = write_list(p, files, nc, &bc);
        for (uint32_t i = 0u; i < nc; i += 1u)
        {
            free(files[i]);
        }

        printf("musl: %u units, %llu bytes\n", nm, (unsigned long long)bm);
        printf("lua: %u units, %llu bytes\n", nl, (unsigned long long)bl);
        printf("ctest: %u units, %llu bytes\n", nc, (unsigned long long)bc);
        if (okm && okl && okc && nm == 1336u && nl == 33u && nc == 220u)
        {
            rc = 0;
        }
    }
    return rc;
}
