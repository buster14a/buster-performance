#define _GNU_SOURCE
#include <errno.h>
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

typedef struct PerfEventRow
{
    char name[128];
    double value;
    double runtime;
    double pcnt;
    bool seen;
} PerfEventRow;

static bool extract_json_str(const char* line, const char* key, char* out, size_t out_cap)
{
    char pat[160];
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
                while (*p != '\0' && *p != '"' && n + 1u < out_cap)
                {
                    out[n++] = *p++;
                }
                out[n] = '\0';
                ok = (*p == '"');
            }
        }
    }
    return ok;
}

static bool extract_json_num(const char* line, const char* key, double* out)
{
    char pat[160];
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

static int parse_and_verify(const char* json_path, const char* label, const char* cpus, const char* events_csv)
{
    int rc = 0;
    PerfEventRow req[8];
    size_t req_n = 0u;
    {
        const char* s = events_csv;
        while (*s != '\0' && req_n < 8u)
        {
            const char* comma = strchr(s, ',');
            size_t len = (comma != NULL) ? (size_t)(comma - s) : strlen(s);
            if (len > 0u && len < sizeof(req[0].name))
            {
                memset(&req[req_n], 0, sizeof(req[req_n]));
                memcpy(req[req_n].name, s, len);
                req[req_n].name[len] = '\0';
                req_n += 1u;
            }
            if (comma == NULL) break;
            s = comma + 1;
        }
    }

    FILE* f = fopen(json_path, "r");
    if (f == NULL)
    {
        fprintf(stderr, "perf_wrap: cannot open %s: %s\n", json_path, strerror(errno));
        rc = 4;
    }
    else
    {
        char line[4096];
        while (fgets(line, sizeof(line), f) != NULL)
        {
            if (line[0] != '{') continue;
            char ev[128];
            if (!extract_json_str(line, "event", ev, sizeof(ev))) continue;
            double val = 0.0;
            double rt = 0.0;
            double pct = 0.0;
            if (!extract_json_num(line, "counter-value", &val) ||
                !extract_json_num(line, "event-runtime", &rt) ||
                !extract_json_num(line, "pcnt-running", &pct))
            {
                fprintf(stderr, "perf_wrap: bad numeric fields for %s in %s\n", ev, json_path);
                rc = 5;
                break;
            }
            for (size_t i = 0u; i < req_n; i += 1u)
            {
                if (strcmp(req[i].name, ev) == 0)
                {
                    req[i].value = val;
                    req[i].runtime = rt;
                    req[i].pcnt = pct;
                    req[i].seen = true;
                }
            }
        }
        fclose(f);
    }

    if (rc == 0)
    {
        double min_pct = 100.0;
        for (size_t i = 0u; i < req_n; i += 1u)
        {
            if (!req[i].seen)
            {
                fprintf(stderr, "perf_wrap: missing event %s in %s\n", req[i].name, json_path);
                rc = 6;
                break;
            }
            if (req[i].runtime <= 0.0 || req[i].pcnt < 99.99 || req[i].pcnt > 100.01)
            {
                fprintf(stderr, "perf_wrap: FAILED hygiene on %s %s: runtime=%.0f pcnt=%.2f\n",
                        label, req[i].name, req[i].runtime, req[i].pcnt);
                rc = 7;
                break;
            }
            if (req[i].pcnt < min_pct) min_pct = req[i].pcnt;
        }
        if (rc == 0)
        {
            printf("PERF\t%s\tcpus=%s\trunning_pct=%.2f", label, cpus, min_pct);
            for (size_t i = 0u; i < req_n; i += 1u)
            {
                printf("\t%s=%.0f", req[i].name, req[i].value);
            }
            printf("\n");
            fflush(stdout);
        }
    }
    return rc;
}

int main(int argc, char** argv)
{
    int rc = 0;
    if (argc < 6)
    {
        fprintf(stderr, "usage: perf_wrap CPUS LABEL OUT_JSON EVENTS CMD [ARGS...]\n");
        rc = 2;
    }
    else
    {
        const char* cpus = argv[1];
        const char* label = argv[2];
        const char* out_json = argv[3];
        const char* events = argv[4];

        size_t ev_count = 1u;
        for (const char* p = events; *p != '\0'; p += 1)
        {
            if (*p == ',') ev_count += 1u;
        }
        if (ev_count > 4u)
        {
            fprintf(stderr, "perf_wrap: refusing >4 events (%zu): %s\n", ev_count, events);
            rc = 2;
        }
        else
        {
            int cmd_n = argc - 5;
            char** pargv = calloc((size_t)(cmd_n + 12), sizeof(char*));
            if (pargv == NULL)
            {
                rc = 3;
            }
            else
            {
                int k = 0;
                pargv[k++] = (char*)"perf";
                pargv[k++] = (char*)"stat";
                pargv[k++] = (char*)"-C";
                pargv[k++] = (char*)cpus;
                pargv[k++] = (char*)"-j";
                pargv[k++] = (char*)"-o";
                pargv[k++] = (char*)out_json;
                pargv[k++] = (char*)"-e";
                pargv[k++] = (char*)events;
                pargv[k++] = (char*)"--";
                for (int i = 0; i < cmd_n; i += 1)
                {
                    pargv[k++] = argv[5 + i];
                }
                pargv[k] = NULL;

                pid_t pid = fork();
                if (pid < 0)
                {
                    fprintf(stderr, "perf_wrap: fork failed: %s\n", strerror(errno));
                    rc = 3;
                }
                else if (pid == 0)
                {
                    execvp("perf", pargv);
                    _exit(127);
                }
                else
                {
                    int status = 0;
                    while (waitpid(pid, &status, 0) < 0 && errno == EINTR) {}
                    if (!WIFEXITED(status) || WEXITSTATUS(status) != 0)
                    {
                        fprintf(stderr, "perf_wrap: child failed status=%d\n", status);
                        rc = WIFEXITED(status) ? WEXITSTATUS(status) : 128;
                    }
                    else
                    {
                        rc = parse_and_verify(out_json, label, cpus, events);
                    }
                }
                free(pargv);
            }
        }
    }
    return rc;
}
