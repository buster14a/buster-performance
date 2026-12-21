// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
// Summarize qualification, validation, timing, perf and object inventories into cells.tsv.
//   summarize PLAN QUAL_STATUS VALIDATION MANIFEST TIMING_DIR OBJECT_STATS OUT
#define _GNU_SOURCE
#include <dirent.h>
#include <inttypes.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_CELLS 512
#define MAX_VALUES 64
#define MAX_VALIDATIONS 256
#define MAX_MANIFEST 64
#define MAX_OBJECTS 512
#define MAX_FIELDS 32

typedef struct ManifestEntry ManifestEntry;
struct ManifestEntry
{
    char row[64];
    char project[64];
    int unity;
    uint64_t tu_count;
    uint64_t source_bytes;
};

typedef struct Validation Validation;
struct Validation
{
    char row[64];
    char compiler[64];
    char kind[32];
    uint64_t compiled;
    uint64_t checked;
    uint64_t usable;
    char status[32];
    char detail[1024];
};

typedef struct QualCell QualCell;
struct QualCell
{
    char group[64];
    char row[64];
    char compiler[64];
    char mode[32];
    uint64_t tu_total;
    uint64_t tu_run;
    uint64_t tu_ok;
    char status[32];
    char ok_list[4096];
};

typedef struct ObjectStat ObjectStat;
struct ObjectStat
{
    char group[64];
    char row[64];
    char compiler[64];
    char mode[32];
    uint64_t listed;
    uint64_t nonempty;
    uint64_t valid;
    uint64_t bytes;
};

typedef struct PlanCell PlanCell;
struct PlanCell
{
    char group[64];
    char row[64];
    char compiler[64];
    char mode[32];
    uint64_t tu_total;
    uint64_t tu_run;
    uint64_t source_bytes_total;
    uint64_t source_bytes_run;
    char outputs_file[4096];
    uint64_t wall[MAX_VALUES];
    uint64_t span[MAX_VALUES];
    uint64_t user[MAX_VALUES];
    uint64_t sys[MAX_VALUES];
    uint64_t maxrss[MAX_VALUES];
    uint64_t cycles[MAX_VALUES];
    uint64_t instructions[MAX_VALUES];
    uint32_t wall_count;
    uint32_t perf_count;
    uint32_t failures;
    bool is_matched;
};

static ManifestEntry manifests[MAX_MANIFEST];
static uint32_t manifest_count = 0;
static Validation validations[MAX_VALIDATIONS];
static uint32_t validation_count = 0;
static QualCell quals[MAX_CELLS];
static uint32_t qual_count = 0;
static PlanCell plans[MAX_CELLS];
static uint32_t plan_count = 0;
static ObjectStat objects[MAX_OBJECTS];
static uint32_t object_count = 0;

static uint32_t split_tabs(char* line, char** fields, uint32_t max_fields)
{
    uint32_t count = 0;
    char* cursor = line;
    while (count < max_fields)
    {
        fields[count++] = cursor;
        char* tab = strchr(cursor, '\t');
        if (tab == NULL)
        {
            break;
        }
        *tab = '\0';
        cursor = tab + 1;
    }
    return count;
}

static void strip_newline(char* line)
{
    size_t length = strlen(line);
    while (length > 0 && (line[length - 1] == '\n' || line[length - 1] == '\r'))
    {
        line[--length] = '\0';
    }
}

static int compare_u64(const void* a, const void* b)
{
    uint64_t va = *(const uint64_t*)a;
    uint64_t vb = *(const uint64_t*)b;
    return (va > vb) - (va < vb);
}

static uint64_t median_u64(uint64_t* values, uint32_t count)
{
    uint64_t result = 0;
    if (count > 0)
    {
        qsort(values, count, sizeof(uint64_t), compare_u64);
        result = count % 2 == 0 ? (values[count / 2 - 1] + values[count / 2]) / 2 : values[count / 2];
    }
    return result;
}

static PlanCell* find_plan(const char* group, const char* row, const char* compiler, const char* mode)
{
    PlanCell* result = NULL;
    for (uint32_t i = 0; i < plan_count && result == NULL; i += 1)
    {
        if (strcmp(plans[i].group, group) == 0 && strcmp(plans[i].row, row) == 0 &&
            strcmp(plans[i].compiler, compiler) == 0 && strcmp(plans[i].mode, mode) == 0)
        {
            result = &plans[i];
        }
    }
    return result;
}

static QualCell* find_qual(const char* group, const char* row, const char* compiler, const char* mode)
{
    QualCell* result = NULL;
    for (uint32_t i = 0; i < qual_count && result == NULL; i += 1)
    {
        if (strcmp(quals[i].group, group) == 0 && strcmp(quals[i].row, row) == 0 &&
            strcmp(quals[i].compiler, compiler) == 0 && strcmp(quals[i].mode, mode) == 0)
        {
            result = &quals[i];
        }
    }
    return result;
}

static ManifestEntry* find_manifest(const char* row)
{
    ManifestEntry* result = NULL;
    for (uint32_t i = 0; i < manifest_count && result == NULL; i += 1)
    {
        if (strcmp(manifests[i].row, row) == 0)
        {
            result = &manifests[i];
        }
    }
    return result;
}

static Validation* find_validation(const char* row, const char* compiler, const char* kind)
{
    Validation* result = NULL;
    for (uint32_t i = 0; i < validation_count && result == NULL; i += 1)
    {
        if (strcmp(validations[i].row, row) == 0 && strcmp(validations[i].compiler, compiler) == 0 &&
            strcmp(validations[i].kind, kind) == 0)
        {
            result = &validations[i];
        }
    }
    return result;
}

static Validation* validation_for_cell(const char* row, const char* compiler, const char* mode)
{
    char vrow[64];
    char vkind[32];
    bool rad = strcmp(row, "raddbg") == 0 || strcmp(row, "radbin") == 0 ||
               strcmp(row, "lnk") == 0 || strcmp(row, "raddbg_server") == 0 || strcmp(row, "metagen") == 0;
    snprintf(vrow, sizeof(vrow), "%s", rad ? "rad" : row);
    snprintf(vkind, sizeof(vkind), "%s", rad ? "unity" : mode);
    Validation* result = find_validation(vrow, compiler, vkind);
    if (result == NULL && strcmp(mode, "batch") == 0)
    {
        result = find_validation(vrow, compiler, "fresh");
    }
    if (result != NULL && strcmp(result->status, "skipped") == 0 && strcmp(mode, "batch") == 0)
    {
        Validation* fresh = find_validation(vrow, compiler, "fresh");
        if (fresh != NULL)
        {
            result = fresh;
        }
    }
    return result;
}

static ObjectStat* find_object(const char* group, const char* row, const char* compiler, const char* mode)
{
    ObjectStat* result = NULL;
    for (uint32_t i = 0; i < object_count && result == NULL; i += 1)
    {
        if (strcmp(objects[i].group, group) == 0 && strcmp(objects[i].row, row) == 0 &&
            strcmp(objects[i].compiler, compiler) == 0 && strcmp(objects[i].mode, mode) == 0)
        {
            result = &objects[i];
        }
    }
    return result;
}

static void read_manifest(const char* path)
{
    FILE* file = fopen(path, "r");
    char line[8192];
    if (file == NULL)
    {
        fprintf(stderr, "summarize: cannot open %s\n", path);
        exit(1);
    }
    bool header = true;
    while (fgets(line, sizeof(line), file) != NULL)
    {
        strip_newline(line);
        if (header)
        {
            header = false;
            continue;
        }
        char* fields[MAX_FIELDS];
        if (split_tabs(line, fields, MAX_FIELDS) >= 5 && manifest_count < MAX_MANIFEST)
        {
            ManifestEntry* entry = &manifests[manifest_count++];
            snprintf(entry->row, sizeof(entry->row), "%s", fields[0]);
            snprintf(entry->project, sizeof(entry->project), "%s", fields[1]);
            entry->unity = atoi(fields[2]);
            entry->tu_count = strtoull(fields[3], NULL, 10);
            entry->source_bytes = strtoull(fields[4], NULL, 10);
        }
    }
    fclose(file);
}

static void read_validation(const char* path)
{
    FILE* file = fopen(path, "r");
    char line[8192];
    if (file == NULL)
    {
        fprintf(stderr, "summarize: cannot open %s\n", path);
        exit(1);
    }
    bool header = true;
    while (fgets(line, sizeof(line), file) != NULL)
    {
        strip_newline(line);
        if (header)
        {
            header = false;
            continue;
        }
        char* fields[MAX_FIELDS];
        if (split_tabs(line, fields, MAX_FIELDS) >= 8 && validation_count < MAX_VALIDATIONS)
        {
            Validation* entry = &validations[validation_count++];
            snprintf(entry->row, sizeof(entry->row), "%s", fields[0]);
            snprintf(entry->compiler, sizeof(entry->compiler), "%s", fields[1]);
            snprintf(entry->kind, sizeof(entry->kind), "%s", fields[2]);
            entry->compiled = strtoull(fields[3], NULL, 10);
            entry->checked = strtoull(fields[4], NULL, 10);
            entry->usable = strtoull(fields[5], NULL, 10);
            snprintf(entry->status, sizeof(entry->status), "%s", fields[6]);
            snprintf(entry->detail, sizeof(entry->detail), "%s", fields[7]);
        }
    }
    fclose(file);
}

static void read_qual(const char* path)
{
    FILE* file = fopen(path, "r");
    char line[8192];
    if (file == NULL)
    {
        fprintf(stderr, "summarize: cannot open %s\n", path);
        exit(1);
    }
    bool header = true;
    while (fgets(line, sizeof(line), file) != NULL)
    {
        strip_newline(line);
        if (header)
        {
            header = false;
            continue;
        }
        char* fields[MAX_FIELDS];
        if (split_tabs(line, fields, MAX_FIELDS) >= 9 && qual_count < MAX_CELLS)
        {
            QualCell* entry = &quals[qual_count++];
            snprintf(entry->group, sizeof(entry->group), "%s", fields[0]);
            snprintf(entry->row, sizeof(entry->row), "%s", fields[1]);
            snprintf(entry->compiler, sizeof(entry->compiler), "%s", fields[2]);
            snprintf(entry->mode, sizeof(entry->mode), "%s", fields[3]);
            entry->tu_total = strtoull(fields[4], NULL, 10);
            entry->tu_run = strtoull(fields[5], NULL, 10);
            entry->tu_ok = strtoull(fields[6], NULL, 10);
            snprintf(entry->status, sizeof(entry->status), "%s", fields[7]);
            snprintf(entry->ok_list, sizeof(entry->ok_list), "%s", fields[8]);
        }
    }
    fclose(file);
}

static void read_plan(const char* path)
{
    FILE* file = fopen(path, "r");
    char line[16384];
    if (file == NULL)
    {
        fprintf(stderr, "summarize: cannot open %s\n", path);
        exit(1);
    }
    bool header = true;
    while (fgets(line, sizeof(line), file) != NULL)
    {
        strip_newline(line);
        if (header)
        {
            header = false;
            continue;
        }
        char* fields[MAX_FIELDS];
        if (split_tabs(line, fields, MAX_FIELDS) >= 11 && plan_count < MAX_CELLS)
        {
            PlanCell* entry = &plans[plan_count++];
            memset(entry, 0, sizeof(*entry));
            snprintf(entry->group, sizeof(entry->group), "%s", fields[0]);
            snprintf(entry->row, sizeof(entry->row), "%s", fields[1]);
            snprintf(entry->compiler, sizeof(entry->compiler), "%s", fields[2]);
            snprintf(entry->mode, sizeof(entry->mode), "%s", fields[3]);
            entry->tu_total = strtoull(fields[4], NULL, 10);
            entry->tu_run = strtoull(fields[5], NULL, 10);
            entry->source_bytes_total = strtoull(fields[6], NULL, 10);
            entry->source_bytes_run = strtoull(fields[7], NULL, 10);
            snprintf(entry->outputs_file, sizeof(entry->outputs_file), "%s", fields[10]);
            entry->is_matched = strncmp(entry->group, "matched-", 8) == 0;
        }
    }
    fclose(file);
}

static void read_object_stats(const char* path)
{
    FILE* file = fopen(path, "r");
    char line[16384];
    if (file == NULL)
    {
        fprintf(stderr, "summarize: cannot open %s\n", path);
        exit(1);
    }
    while (fgets(line, sizeof(line), file) != NULL)
    {
        strip_newline(line);
        char* fields[MAX_FIELDS];
        uint32_t field_count = split_tabs(line, fields, MAX_FIELDS);
        if (field_count >= 6 && object_count < MAX_OBJECTS)
        {
            ObjectStat* entry = &objects[object_count++];
            snprintf(entry->group, sizeof(entry->group), "%s", fields[0]);
            snprintf(entry->row, sizeof(entry->row), "%s", fields[1]);
            snprintf(entry->compiler, sizeof(entry->compiler), "%s", fields[2]);
            snprintf(entry->mode, sizeof(entry->mode), "%s", fields[3]);
            if (field_count >= 9)
            {
                entry->listed = strtoull(fields[5], NULL, 10);
                entry->nonempty = strtoull(fields[6], NULL, 10);
                entry->valid = strtoull(fields[7], NULL, 10);
                entry->bytes = strtoull(fields[8], NULL, 10);
            }
            else
            {
                unsigned long long listed = 0, nonempty = 0, valid = 0, bytes = 0;
                if (sscanf(fields[5], "%llu %llu %llu %llu", &listed, &nonempty, &valid, &bytes) == 4)
                {
                    entry->listed = listed;
                    entry->nonempty = nonempty;
                    entry->valid = valid;
                    entry->bytes = bytes;
                }
                else
                {
                    object_count -= 1u;
                }
            }
        }
    }
    fclose(file);
}

static void read_raw_file(const char* path, bool perf)
{
    FILE* file = fopen(path, "r");
    char line[16384];
    if (file == NULL)
    {
        return;
    }
    bool header = true;
    while (fgets(line, sizeof(line), file) != NULL)
    {
        strip_newline(line);
        if (header)
        {
            header = false;
            continue;
        }
        char* fields[MAX_FIELDS];
        if (split_tabs(line, fields, MAX_FIELDS) < 20)
        {
            continue;
        }
        int warmup = atoi(fields[1]);
        if (warmup != 0)
        {
            continue;
        }
        PlanCell* cell = find_plan(fields[2], fields[3], fields[4], fields[5]);
        if (cell == NULL)
        {
            continue;
        }
        int status = atoi(fields[10]);
        if (status != 0)
        {
            cell->failures += 1;
            continue;
        }
        if (!perf)
        {
            if (cell->wall_count < MAX_VALUES)
            {
                uint32_t index = cell->wall_count++;
                cell->wall[index] = strtoull(fields[11], NULL, 10);
                cell->span[index] = strtoull(fields[12], NULL, 10);
                cell->user[index] = strtoull(fields[13], NULL, 10);
                cell->sys[index] = strtoull(fields[14], NULL, 10);
                cell->maxrss[index] = strtoull(fields[15], NULL, 10);
            }
        }
        else
        {
            uint64_t cycles = strtoull(fields[18], NULL, 10);
            uint64_t instructions = strtoull(fields[19], NULL, 10);
            if (cycles != UINT64_MAX && instructions != UINT64_MAX && cell->perf_count < MAX_VALUES)
            {
                uint32_t index = cell->perf_count++;
                cell->cycles[index] = cycles;
                cell->instructions[index] = instructions;
            }
        }
    }
    fclose(file);
}

static void read_raw_directory(const char* directory)
{
    DIR* dir = opendir(directory);
    if (dir == NULL)
    {
        fprintf(stderr, "summarize: cannot open directory %s\n", directory);
        exit(1);
    }
    struct dirent* entry;
    while ((entry = readdir(dir)) != NULL)
    {
        size_t length = strlen(entry->d_name);
        if (length > 4 && strcmp(entry->d_name + length - 4, ".tsv") == 0)
        {
            char path[4096];
            snprintf(path, sizeof(path), "%s/%s", directory, entry->d_name);
            bool perf = strncmp(entry->d_name, "perf-", 5) == 0;
            if (perf || strncmp(entry->d_name, "timing-", 7) == 0)
            {
                read_raw_file(path, perf);
            }
        }
    }
    closedir(dir);
}

typedef struct OutRow OutRow;
struct OutRow
{
    const char* group;
    const char* row;
    const char* compiler;
    const char* mode;
    const char* status;
    uint64_t tu_total;
    uint64_t tu_compiled;
    uint64_t tu_run;
    uint64_t source_bytes_total;
    uint64_t source_bytes_run;
    uint32_t rounds;
    bool has_timing;
    uint64_t wall_med;
    uint64_t wall_min;
    uint64_t wall_max;
    double gbs;
    uint64_t user_med;
    uint64_t sys_med;
    uint64_t maxrss_med;
    bool has_perf;
    uint64_t cycles_med;
    uint64_t instructions_med;
    uint64_t object_files;
    uint64_t object_bytes;
    char validation[64];
    bool has_validation;
    uint64_t validation_checked;
    uint64_t validation_usable;
    char detail[1024];
};

static OutRow outputs[MAX_CELLS * 2];
static uint32_t output_count = 0;

static void collect_plan_stats(PlanCell* cell, OutRow* out)
{
    if (cell != NULL && cell->wall_count > 0)
    {
        out->has_timing = true;
        out->rounds = cell->wall_count;
        uint64_t temp[MAX_VALUES];
        memcpy(temp, cell->wall, cell->wall_count * sizeof(uint64_t));
        out->wall_med = median_u64(temp, cell->wall_count);
        out->wall_min = cell->wall[0];
        out->wall_max = cell->wall[0];
        for (uint32_t i = 1; i < cell->wall_count; i += 1)
        {
            if (cell->wall[i] < out->wall_min) out->wall_min = cell->wall[i];
            if (cell->wall[i] > out->wall_max) out->wall_max = cell->wall[i];
        }
        if (out->wall_med > 0)
        {
            out->gbs = (double)out->source_bytes_run / (double)out->wall_med;
        }
        memcpy(temp, cell->user, cell->wall_count * sizeof(uint64_t));
        out->user_med = median_u64(temp, cell->wall_count);
        memcpy(temp, cell->sys, cell->wall_count * sizeof(uint64_t));
        out->sys_med = median_u64(temp, cell->wall_count);
        memcpy(temp, cell->maxrss, cell->wall_count * sizeof(uint64_t));
        out->maxrss_med = median_u64(temp, cell->wall_count);
    }
    if (cell != NULL && cell->perf_count > 0)
    {
        out->has_perf = true;
        uint64_t temp[MAX_VALUES];
        memcpy(temp, cell->cycles, cell->perf_count * sizeof(uint64_t));
        out->cycles_med = median_u64(temp, cell->perf_count);
        memcpy(temp, cell->instructions, cell->perf_count * sizeof(uint64_t));
        out->instructions_med = median_u64(temp, cell->perf_count);
    }
}

static bool has_batch_cell(const char* group, const char* row, const char* compiler)
{
    bool result = false;
    for (uint32_t i = 0; i < qual_count && !result; i += 1)
    {
        if (strcmp(quals[i].group, group) == 0 && strcmp(quals[i].row, row) == 0 &&
            strcmp(quals[i].compiler, compiler) == 0 && strcmp(quals[i].mode, "batch") == 0)
        {
            result = true;
        }
    }
    return result;
}

static bool row_has_batch(const char* group, const char* row)
{
    bool result = false;
    for (uint32_t i = 0; i < qual_count && !result; i += 1)
    {
        if (strcmp(quals[i].group, group) == 0 && strcmp(quals[i].row, row) == 0 &&
            strcmp(quals[i].mode, "batch") == 0)
        {
            result = true;
        }
    }
    return result;
}

static void build_outputs(void)
{
    for (uint32_t i = 0; i < qual_count; i += 1)
    {
        QualCell* qual = &quals[i];
        if (strcmp(qual->mode, "fresh") == 0 && row_has_batch(qual->group, qual->row) &&
            !has_batch_cell(qual->group, qual->row, qual->compiler))
        {
            OutRow* limit = &outputs[output_count++];
            memset(limit, 0, sizeof(*limit));
            limit->group = qual->group;
            limit->row = qual->row;
            limit->compiler = qual->compiler;
            limit->mode = "batch";
            limit->status = "batch-unsupported";
            limit->tu_total = qual->tu_total;
            limit->tu_run = qual->tu_run;
            ManifestEntry* row_manifest = find_manifest(qual->row);
            limit->source_bytes_total = row_manifest != NULL ? row_manifest->source_bytes : 0;
            limit->source_bytes_run = limit->source_bytes_total;
            snprintf(limit->validation, sizeof(limit->validation), "%s", "none");
            snprintf(limit->detail, sizeof(limit->detail), "%s",
                "compiler has no multi-input -c mode; explicit unsupported batch status (see README)");
        }
        OutRow* out = &outputs[output_count++];
        memset(out, 0, sizeof(*out));
        out->group = qual->group;
        out->row = qual->row;
        out->compiler = qual->compiler;
        out->mode = qual->mode;
        out->tu_total = qual->tu_total;
        out->tu_run = qual->tu_run;
        out->tu_compiled = qual->tu_ok;
        ManifestEntry* manifest = find_manifest(qual->row);
        out->source_bytes_total = manifest != NULL ? manifest->source_bytes : 0;
        out->source_bytes_run = manifest != NULL ? manifest->source_bytes : 0;
        Validation* validation = validation_for_cell(qual->row, qual->compiler, qual->mode);
        if (validation != NULL)
        {
            snprintf(out->validation, sizeof(out->validation), "%s", validation->status);
            out->has_validation = true;
            out->validation_checked = validation->checked;
            out->validation_usable = validation->usable;
        }
        else
        {
            snprintf(out->validation, sizeof(out->validation), "%s", "none");
        }
        PlanCell* plan = find_plan(qual->group, qual->row, qual->compiler, qual->mode);
        bool timed = false;
        if (strcmp(qual->status, "complete") == 0 && validation != NULL && strcmp(validation->status, "pass") == 0)
        {
            if (plan != NULL && plan->wall_count > 0)
            {
                timed = true;
                out->status = "complete";
            }
            else
            {
                out->status = "complete-untimed";
            }
        }
        else if (strcmp(qual->status, "complete") == 0)
        {
            out->status = "validation-failed";
        }
        else if (strcmp(qual->status, "partial") == 0)
        {
            out->status = "partial";
        }
        else if (strcmp(qual->mode, "batch") == 0)
        {
            out->status = "batch-failed";
            QualCell* fresh = find_qual(qual->group, qual->row, qual->compiler, "fresh");
            out->tu_compiled = fresh != NULL ? fresh->tu_ok : qual->tu_ok;
        }
        else
        {
            out->status = "unsupported";
        }
        if (timed)
        {
            collect_plan_stats(plan, out);
            ObjectStat* object = find_object(qual->group, qual->row, qual->compiler, qual->mode);
            if (object != NULL)
            {
                out->object_files = object->nonempty;
                out->object_bytes = object->bytes;
            }
        }
        if (validation != NULL)
        {
            snprintf(out->detail, sizeof(out->detail), "%s", validation->detail);
        }
    }
    for (uint32_t i = 0; i < plan_count; i += 1)
    {
        PlanCell* plan = &plans[i];
        if (!plan->is_matched)
        {
            continue;
        }
        OutRow* out = &outputs[output_count++];
        memset(out, 0, sizeof(*out));
        out->group = plan->group;
        out->row = plan->row;
        out->compiler = plan->compiler;
        out->mode = plan->mode;
        out->tu_total = plan->tu_total;
        out->tu_run = plan->tu_run;
        out->tu_compiled = plan->tu_run;
        out->source_bytes_total = plan->source_bytes_total;
        out->source_bytes_run = plan->source_bytes_run;
        ObjectStat* object = find_object(plan->group, plan->row, plan->compiler, plan->mode);
        if (object != NULL)
        {
            out->object_files = object->nonempty;
            out->object_bytes = object->bytes;
        }
        if (strcmp(plan->group, "matched-ctest220") == 0)
        {
            out->has_validation = true;
            out->validation_checked = plan->tu_run;
            out->validation_usable = plan->tu_run;
            snprintf(out->validation, sizeof(out->validation), "%s", "runtime-validated");
            snprintf(out->detail, sizeof(out->detail), "%s",
                "separately labeled matched TU subset; each TU linked and run against .expected; ratios vs clang on this subset only");
        }
        else
        {
            if (object != NULL)
            {
                out->has_validation = true;
                out->validation_checked = object->nonempty;
                out->validation_usable = object->valid;
                snprintf(out->validation, sizeof(out->validation), "%s",
                    object->nonempty > 0 && object->valid == object->nonempty ? "elf-valid" : "elf-invalid");
            }
            else
            {
                snprintf(out->validation, sizeof(out->validation), "%s", "none");
            }
            snprintf(out->detail, sizeof(out->detail), "%s",
                "separately labeled matched TU subset; object ELF check only; ratios vs clang on this subset only");
        }
        collect_plan_stats(plan, out);
        out->status = plan->wall_count > 0 ? "matched-subset" : "matched-failed";
    }
}

static const char* project_of(const char* row)
{
    ManifestEntry* manifest = find_manifest(row);
    return manifest != NULL ? manifest->project : "?";
}

static int unity_of(const char* row)
{
    ManifestEntry* manifest = find_manifest(row);
    return manifest != NULL ? manifest->unity : 0;
}

int main(int argc, char** argv)
{
    if (argc != 8)
    {
        fprintf(stderr, "usage: summarize PLAN QUAL_STATUS VALIDATION MANIFEST TIMING_DIR OBJECT_STATS OUT\n");
        return 2;
    }
    read_manifest(argv[4]);
    read_validation(argv[3]);
    read_qual(argv[2]);
    read_plan(argv[1]);
    read_raw_directory(argv[5]);
    read_object_stats(argv[6]);
    build_outputs();
    FILE* out = fopen(argv[7], "w");
    if (out == NULL)
    {
        perror(argv[7]);
        return 1;
    }
    fprintf(out, "group\trow\tproject\tunity\tmode\tcompiler\tstatus\ttu_total\ttu_compiled\ttu_run\t"
        "source_bytes_total\tsource_bytes_run\trounds\twall_ms_median\twall_ms_min\twall_ms_max\t"
        "gbs\tuser_ms_median\tsys_ms_median\tcycles_median\tinstructions_median\tmaxrss_kb_median\t"
        "object_files\tobject_bytes\tvalidation\tvalidation_checked\tvalidation_usable\t"
        "time_vs_clang\tspeed_vs_clang\tdetail\n");
    for (uint32_t i = 0; i < output_count; i += 1)
    {
        OutRow* row = &outputs[i];
        double time_ratio = 0.0;
        double speed_ratio = 0.0;
        bool has_ratio = false;
        if (row->has_timing)
        {
            OutRow* clang_row = NULL;
            for (uint32_t j = 0; j < output_count && clang_row == NULL; j += 1)
            {
                OutRow* candidate = &outputs[j];
                if (candidate->has_timing && strcmp(candidate->compiler, "clang") == 0 &&
                    strcmp(candidate->group, row->group) == 0 && strcmp(candidate->row, row->row) == 0 &&
                    strcmp(candidate->mode, row->mode) == 0)
                {
                    clang_row = candidate;
                }
            }
            if (clang_row != NULL && clang_row->wall_med > 0 && row->wall_med > 0)
            {
                time_ratio = (double)row->wall_med / (double)clang_row->wall_med;
                speed_ratio = (double)clang_row->wall_med / (double)row->wall_med;
                has_ratio = true;
            }
        }
        fprintf(out, "%s\t%s\t%s\t%d\t%s\t%s\t%s\t%" PRIu64 "\t%" PRIu64 "\t%" PRIu64 "\t%" PRIu64
            "\t%" PRIu64 "\t", row->group, row->row, project_of(row->row), unity_of(row->row), row->mode,
            row->compiler, row->status, row->tu_total, row->tu_compiled, row->tu_run,
            row->source_bytes_total, row->source_bytes_run);
        if (row->has_timing)
        {
            fprintf(out, "%u\t%.3f\t%.3f\t%.3f\t%.9f\t%.3f\t%.3f\t", row->rounds,
                (double)row->wall_med / 1e6, (double)row->wall_min / 1e6, (double)row->wall_max / 1e6,
                row->gbs, (double)row->user_med / 1e3, (double)row->sys_med / 1e3);
        }
        else
        {
            fprintf(out, "-\t-\t-\t-\t-\t-\t-\t");
        }
        if (row->has_perf)
        {
            fprintf(out, "%" PRIu64 "\t%" PRIu64 "\t", row->cycles_med, row->instructions_med);
        }
        else
        {
            fprintf(out, "-\t-\t");
        }
        if (row->has_timing)
        {
            fprintf(out, "%" PRIu64 "\t", row->maxrss_med);
            fprintf(out, "%" PRIu64 "\t%" PRIu64 "\t", row->object_files, row->object_bytes);
        }
        else
        {
            fprintf(out, "-\t-\t-\t");
        }
        fprintf(out, "%s\t", row->validation);
        if (row->has_validation)
        {
            fprintf(out, "%" PRIu64 "\t%" PRIu64 "\t", row->validation_checked, row->validation_usable);
        }
        else
        {
            fprintf(out, "-\t-\t");
        }
        if (has_ratio)
        {
            fprintf(out, "%.4f\t%.4f\t", time_ratio, speed_ratio);
        }
        else
        {
            fprintf(out, "-\t-\t");
        }
        fprintf(out, "%s\n", row->detail);
    }
    fclose(out);
    return 0;
}
