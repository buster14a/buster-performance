#define _GNU_SOURCE
#include <dirent.h>
#include <errno.h>
#include <limits.h>
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifndef PATH_MAX
#define PATH_MAX 4096
#endif

static int cmp_str(const void* a, const void* b)
{
    return strcmp(*(const char* const*)a, *(const char* const*)b);
}

static bool ends_with(const char* s, const char* suf)
{
    size_t ls = strlen(s);
    size_t lf = strlen(suf);
    return (ls >= lf && strcmp(s + ls - lf, suf) == 0);
}

static bool extract_json_str(const char* line, const char* key, char* out, size_t cap)
{
    char pat[128];
    snprintf(pat, sizeof(pat), "\"%s\"", key);
    const char* p = strstr(line, pat);
    bool ok = false;
    if (p != NULL)
    {
        p = strchr(p + strlen(pat), ':');
        if (p != NULL)
        {
            p += 1;
            while (*p == ' ' || *p == '\t') p += 1;
            if (*p == '"')
            {
                p += 1;
                size_t n = 0u;
                while (*p != '\0' && *p != '"' && n + 1u < cap) out[n++] = *p++;
                out[n] = '\0';
                ok = (*p == '"');
            }
        }
    }
    return ok;
}

static bool extract_json_num(const char* line, const char* key, double* out)
{
    char pat[128];
    snprintf(pat, sizeof(pat), "\"%s\"", key);
    const char* p = strstr(line, pat);
    bool ok = false;
    if (p != NULL)
    {
        p = strchr(p + strlen(pat), ':');
        if (p != NULL)
        {
            p += 1;
            while (*p == ' ' || *p == '\t' || *p == '"') p += 1;
            char* endp = NULL;
            double v = strtod(p, &endp);
            if (endp != p && isfinite(v))
            {
                *out = v;
                ok = true;
            }
        }
    }
    return ok;
}

static int audit_perf_dir(const char* perf_dir, const char* out_tsv)
{
    DIR* d = opendir(perf_dir);
    if (d == NULL) return 1;
    char** names = NULL;
    size_t n = 0u;
    size_t cap = 0u;
    struct dirent* de = NULL;
    while ((de = readdir(d)) != NULL)
    {
        if (ends_with(de->d_name, ".json"))
        {
            if (n == cap) { cap = cap ? cap * 2u : 64u; names = realloc(names, cap * sizeof(char*)); }
            names[n++] = strdup(de->d_name);
        }
    }
    closedir(d);
    qsort(names, n, sizeof(char*), cmp_str);

    FILE* out = fopen(out_tsv, "w");
    if (out == NULL) return 1;
    fprintf(out, "file\tevent\tcounter_value\tevent_runtime_ns\tpcnt_running\tpass\n");

    size_t total_rows = 0u;
    size_t pass_rows = 0u;
    size_t files_ok = 0u;
    for (size_t i = 0u; i < n; i += 1u)
    {
        char full[PATH_MAX];
        snprintf(full, sizeof(full), "%s/%s", perf_dir, names[i]);
        FILE* f = fopen(full, "r");
        if (f == NULL) continue;
        char line[4096];
        size_t ev_in_file = 0u;
        bool file_pass = true;
        while (fgets(line, sizeof(line), f) != NULL)
        {
            if (line[0] != '{') continue;
            char ev[128];
            double val = 0.0, rt = 0.0, pct = 0.0;
            if (!extract_json_str(line, "event", ev, sizeof(ev))) continue;
            if (!extract_json_num(line, "counter-value", &val) ||
                !extract_json_num(line, "event-runtime", &rt) ||
                !extract_json_num(line, "pcnt-running", &pct))
            {
                file_pass = false;
                continue;
            }
            ev_in_file += 1u;
            bool row_ok = (rt > 0.0 && pct >= 99.99 && pct <= 100.01);
            if (!row_ok) file_pass = false;
            else pass_rows += 1u;
            total_rows += 1u;
            fprintf(out, "%s\t%s\t%.0f\t%.0f\t%.2f\t%s\n",
                    names[i], ev, val, rt, pct, row_ok ? "PASS" : "FAIL");
        }
        fclose(f);
        if (ev_in_file == 0u || ev_in_file > 4u) file_pass = false;
        if (file_pass) files_ok += 1u;
        free(names[i]);
    }
    free(names);
    fclose(out);
    printf("PERF_AUDIT\tfiles=%zu/%zu\tcounters=%zu/%zu\tall_100pct=%s\n",
           files_ok, n, pass_rows, total_rows,
           (files_ok == n && pass_rows == total_rows && n > 0u) ? "PASS" : "FAIL");
    return (files_ok == n && pass_rows == total_rows && n > 0u) ? 0 : 1;
}

static void trim_nl(char* s)
{
    size_t l = strlen(s);
    while (l > 0u && (s[l - 1u] == '\n' || s[l - 1u] == '\r')) s[--l] = '\0';
}

static int audit_locks_dir(const char* out_dir, const char* out_tsv)
{
    DIR* d = opendir(out_dir);
    if (d == NULL) return 1;
    char** names = NULL;
    size_t n = 0u;
    size_t cap = 0u;
    struct dirent* de = NULL;
    while ((de = readdir(d)) != NULL)
    {
        if (strncmp(de->d_name, "lock_", 5u) == 0 && ends_with(de->d_name, ".log"))
        {
            if (n == cap) { cap = cap ? cap * 2u : 32u; names = realloc(names, cap * sizeof(char*)); }
            names[n++] = strdup(de->d_name);
        }
    }
    closedir(d);
    qsort(names, n, sizeof(char*), cmp_str);

    FILE* out = fopen(out_tsv, "w");
    if (out == NULL) return 1;
    fprintf(out, "log\tbegin_utc\tend_utc\texit_rc\tloadavg_before\tloadavg_after\twaited\tbusy_warning\n");

    for (size_t i = 0u; i < n; i += 1u)
    {
        char full[PATH_MAX];
        snprintf(full, sizeof(full), "%s/%s", out_dir, names[i]);
        FILE* f = fopen(full, "r");
        if (f == NULL) continue;
        char begin_utc[64] = "-";
        char end_utc[64] = "-";
        char rc_str[32] = "-";
        char la_bef[128] = "-";
        char la_aft[128] = "-";
        char line[1024];
        int state = 0;
        while (fgets(line, sizeof(line), f) != NULL)
        {
            trim_nl(line);
            if (strncmp(line, "=== RUN ", 8u) == 0 && strstr(line, " BEGIN ") != NULL)
            {
                const char* p = strstr(line, " BEGIN ") + 7;
                snprintf(begin_utc, sizeof(begin_utc), "%.*s", 20, p);
            }
            else if (strncmp(line, "=== RUN ", 8u) == 0 && strstr(line, " END ") != NULL)
            {
                const char* p = strstr(line, " END ") + 5;
                snprintf(end_utc, sizeof(end_utc), "%.*s", 20, p);
            }
            else if (strcmp(line, "--- BEFORE loadavg ---") == 0) state = 1;
            else if (strcmp(line, "--- AFTER loadavg ---") == 0) state = 2;
            else if (strncmp(line, "--- EXIT ", 9u) == 0)
            {
                snprintf(rc_str, sizeof(rc_str), "%d", atoi(line + 9));
                state = 0;
            }
            else if (state == 1) { snprintf(la_bef, sizeof(la_bef), "%s", line); state = 0; }
            else if (state == 2) { snprintf(la_aft, sizeof(la_aft), "%s", line); state = 0; }
        }
        fclose(f);

        char err_path[PATH_MAX];
        snprintf(err_path, sizeof(err_path), "%s.exclusive_stderr", full);
        int waited = 0;
        int busy = 0;
        FILE* ef = fopen(err_path, "r");
        if (ef != NULL)
        {
            while (fgets(line, sizeof(line), ef) != NULL)
            {
                if (strstr(line, "waiting for the 9700X") != NULL) waited = 1;
                if (strstr(line, "other processes busy") != NULL) busy = 1;
            }
            fclose(ef);
        }
        fprintf(out, "%s\t%s\t%s\t%s\t%s\t%s\t%d\t%d\n",
                names[i], begin_utc, end_utc, rc_str, la_bef, la_aft, waited, busy);
        free(names[i]);
    }
    free(names);
    fclose(out);
    printf("LOCK_AUDIT\tholds=%zu\n", n);
    return 0;
}

int main(int argc, char** argv)
{
    int rc = 2;
    if (argc >= 4 && strcmp(argv[1], "perf") == 0) rc = audit_perf_dir(argv[2], argv[3]);
    else if (argc >= 4 && strcmp(argv[1], "locks") == 0) rc = audit_locks_dir(argv[2], argv[3]);
    return rc;
}
