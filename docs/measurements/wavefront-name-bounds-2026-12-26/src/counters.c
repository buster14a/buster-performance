// Read the counter logs and the existing census normalization from the record root.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct
{
    const char* name;
    double tokens;
    double skip;
    double core[2][4];
    double cache[2][4];
} Project;

static Project projects[] = {
    { .name = "sqlite3" },
    { .name = "shell" },
    { .name = "lua33" },
    { .name = "musl1336" },
    { .name = "ctest220" },
    { .name = "raddbg" },
    { .name = "radbin" },
    { .name = "lnk" },
};

static FILE* open_log(const char* path)
{
    FILE* file = fopen(path, "r");
    if (file == NULL)
    {
        perror(path);
        exit(1);
    }
    return file;
}

static void read_census(Project* project)
{
    char path[512];
    snprintf(path, sizeof(path), "census/%s.json", project->name);
    FILE* file = open_log(path);
    char line[8192];
    while (fgets(line, sizeof(line), file))
    {
        const char* tokens = strstr(line, "\"toks_expanded\":");
        const char* skip = strstr(line, "\"skip_bytes\":");
        if (tokens != NULL)
        {
            project->tokens = strtod(strchr(tokens, ':') + 1, NULL);
        }
        if (skip != NULL)
        {
            project->skip = strtod(strchr(skip, ':') + 1, NULL);
        }
    }
    fclose(file);
    if (project->tokens <= 0.0 || project->skip <= 0.0)
    {
        exit(2);
    }
}

static void read_pass(const char* path, int arm, int cache)
{
    static const char* const names[2][4] = {
        { "cycles:u", "instructions:u", "branch-misses:u", "cycles:k" },
        { "ic_tag_hit_miss.instruction_cache_miss:u", "r20000048f:u", "l2_cache_req_stat.ls_rd_blk_c:u", "cycles:u" },
    };
    FILE* file = open_log(path);
    char line[4096];
    for (size_t i = 0u; i < sizeof(projects) / sizeof(*projects); i += 1u)
    {
        Project* project = &projects[i];
        char input[128] = "";
        while (fgets(line, sizeof(line), file) && sscanf(line, "inputs of %127[^:]", input) != 1)
        {
        }
        if (strcmp(input, project->name) != 0)
        {
            fprintf(stderr, "expected %s in %s, got %s\n", project->name, path, input);
            exit(3);
        }
        for (int j = 0; j < 4; j += 1)
        {
            char event[256];
            double n, pct, ns, run;
            if (fgets(line, sizeof(line), file) == NULL ||
                sscanf(line, "%lf,,%255[^,],%lf%%,%lf,%lf", &n, event, &pct, &ns, &run) != 5 ||
                strcmp(event, names[cache][j]) != 0 || run < 99.5 || !(ns > 0) || !(n > 0))
            {
                fprintf(stderr, "bad counter in %s for %s near %s\n", path, project->name, line);
                exit(4);
            }
            double* values = cache ? project->cache[arm] : project->core[arm];
            values[j] = n;
        }
    }
    fclose(file);
}

int main(int argc, char** argv)
{
    const char* const base = argc > 1 ? argv[1] : "base";
    const char* const head = argc > 2 ? argv[2] : "ready2";
    for (int arm = 0; arm < 2; arm += 1)
    {
        char path[512];
        snprintf(path, sizeof(path), "counters/%s-core.log", arm == 0 ? base : head);
        read_pass(path, arm, 0);
        snprintf(path, sizeof(path), "counters/%s-cache.log", arm == 0 ? base : head);
        read_pass(path, arm, 1);
    }
    puts("project\tarm\tref_tok\tskipped_bytes\tinsn/tok\tmiss/tok\tIPC\tuser_cyc/tok\tL1I_tag/tok\top_cache/tok\tL2DC/tok\tkernel_cyc/tok\td_insn\td_miss\td_user_pct");
    for (size_t i = 0u; i < sizeof(projects) / sizeof(*projects); i += 1u)
    {
        Project* p = &projects[i];
        read_census(p);
        for (int arm = 0; arm < 2; arm += 1)
        {
            const double n = p->tokens;
            const double* c = p->core[arm];
            const double* b = p->core[0];
            const double* d = p->cache[arm];
            printf("%s\t%s\t%.0f\t%.0f\t%.3f\t%.5f\t%.4f\t%.3f\t%.4f\t%.4f\t%.5f\t%.3f\t%.0f\t%.0f\t%+.3f\n",
                   p->name, arm == 0 ? base : head, n, p->skip, c[1] / n, c[2] / n, c[1] / c[0], c[0] / n, d[0] / n,
                   d[1] / n, d[2] / n, c[3] / n, c[1] - b[1], c[2] - b[2], 100.0 * (c[0] / b[0] - 1.0));
        }
    }
    return 0;
}
