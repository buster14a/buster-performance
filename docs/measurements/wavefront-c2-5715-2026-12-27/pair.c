// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// C2, #5715. Audit the paired observations before interpreting a witness.
// Run in the directory containing clean.sha256 and seeds.tsv. Needs jq and GNU sha256sum.
#define _POSIX_C_SOURCE 200809L
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#define BUSTER_C2_UNITS 230u
typedef struct Entry Entry;
struct Entry
{
    char name[256];
    char hash[65];
    bool seen;
};
static Entry inputs[BUSTER_C2_UNITS];
static const char* row;

static void check(bool ok, const char* condition)
{
    if (!ok)
    {
        fprintf(stderr, "%s: cannot certify %s\n", row, condition);
        exit(1);
    }
}

static bool same(const char* x, const char* y)
{
    return strcmp(x, y) == 0;
}

static FILE* read_file(const char* path)
{
    FILE* const file = fopen(path, "r");
    check(file != NULL, path);
    return file;
}

static FILE* pipe_from(const char* command)
{
    FILE* const file = popen(command, "r");
    check(file != NULL, command);
    return file;
}

static unsigned get_number(const char* path)
{
    FILE* const file = read_file(path);
    unsigned value = 0u;
    check(fscanf(file, "%u", &value) == 1 && fclose(file) == 0, path);
    return value;
}

static unsigned count_hits(const char* path)
{
    FILE* const file = read_file(path);
    char id[32];
    unsigned count = 0u;
    while (fscanf(file, "%31s", id) == 1)
    {
        check(same(id, row), "hit provenance");
        count += 1u;
    }
    check(feof(file) && fclose(file) == 0, path);
    return count;
}

static void target_name(char target[256])
{
    FILE* const table = read_file("seeds.tsv");
    char line[2048], id[32], unit[192];
    unsigned found = 0u;
    while (fgets(line, sizeof(line), table) != NULL)
    {
        check(sscanf(line, "%31s %*s %191s", id, unit) == 2, "recipe");
        if (same(row, id))
        {
            snprintf(target, 256, "%s-wf.o", unit);
            found += 1u;
        }
    }
    check(feof(table) && fclose(table) == 0 && found == 1u, "unique seed");
}

static bool verify_inputs(FILE* clean, const char* target, char selected[65])
{
    FILE* const actual = pipe_from("cd objects && LC_ALL=C sha256sum -- *.o");
    char file[256], hash[65], name[256], expected[65];
    unsigned total = 0u, units = 0u;
    bool changed = false;
    while (fscanf(clean, "%64s %255s", expected, name) == 2)
    {
        check(fscanf(actual, "%64s %255s", hash, file) == 2 && same(name, file), "ordered link-input inventory");
        check(strlen(hash) == 64u && (same(hash, expected) || same(name, target)), name);
        total += 1u;
        const size_t n = strlen(name);
        if (n > 5u && same(name + n - 5u, "-wf.o"))
        {
            check(units < BUSTER_C2_UNITS, "corpus size");
            Entry* const input = inputs + units++;
            strcpy(input->name, name);
            strcpy(input->hash, hash);
            if (same(name, target))
            {
                changed = !same(hash, expected);
                strcpy(selected, hash);
            }
        }
    }
    check(feof(clean) && fclose(clean) == 0 && units == BUSTER_C2_UNITS && total == units * 3u, "complete corpus");
    check(fscanf(actual, "%64s", hash) == EOF && pclose(actual) == 0, "no extra objects");
    return changed;
}

static bool verify_gates(const char* target)
{
    static const char* const names[] = {
        "build", "self", "tile", "ctest", "sqlite", "lua", "musl", "rad", "skip", "opt", "san", "cxx", "calls",
    };
    FILE* const log = read_file("gates.log");
    char buf[8192], name[256], status[32];
    unsigned count = 0u;
    bool fail = false, finish = false;
    while (fgets(buf, sizeof(buf), log) != NULL)
    {
        if (sscanf(buf, "==> GATE [%255[^]]]: %31s", name, status) == 2)
        {
            check(!fail && count < 13u && same(name, names[count]), "gate order and exclusions");
            fail = same(status, "FAIL");
            check((fail && same(name, "self")) || same(status, "PASS"), "attributable self failure or pass");
            count += 1u;
        }
        finish |= strstr(buf, fail ? "=== WAVEFRONT GATES: FAILED" : "=== WAVEFRONT GATES: ALL PASS") != NULL;
    }
    check(feof(log) && fclose(log) == 0 && finish && count == (fail ? 2u : 13u), "gate completion");
    FILE* const values = read_file("gate/self-values.log");
    unsigned failures = 0u, reports = 0u, bad = 0u, units = 0u, extra = 0u;
    while (fgets(buf, sizeof(buf), values) != NULL)
    {
        if (sscanf(buf, "FAIL: %191[^:]:", name) == 1)
        {
            strcat(name, "-wf.o");
            check(same(name, target), "self failure on selected unit");
            failures += 1u;
        }
        if (sscanf(buf, "value fixtures: %u failures over %u units and %u in the other checks", &bad, &units, &extra) == 3)
        {
            reports += 1u;
        }
    }
    check(feof(values) && fclose(values) == 0 && reports == 1u && units == BUSTER_C2_UNITS && extra == 0u &&
          bad == failures && failures == (unsigned)fail, "values summary");
    return fail;
}

static void verify_checks(const char* target, const char* producer, const char* tool, char first[128], unsigned* total, unsigned* followed)
{
    // jq decodes the JSON. Compare each name and digest with a physical link input, require all keys once.
    FILE* const records = pipe_from(
        "jq -er 'if .format == \"buster-object-check/1\" and .mode == \"O0\" and .rules == \"1\" "
        "and .tool == \"wf_objcheck\" and (.fallbacks == []) and (.producer == \"../gate/buster-wf-cc\") "
        "and ((.verdict == \"pass\" and .first_failure == null and .functions == .checked) "
        "or (.verdict == \"fail\" and (.first_failure.rule | type == \"string\"))) "
        "then [.object,.object_sha256,.producer_sha256,.tool_sha256,.functions,.checked,.verdict,(.first_failure.rule // \"-\")] "
        "| @tsv else error(\"unexpected checker record\") end' checker.jsonl");
    char name[256], hash[65], compiler[65], checker[65], verdict[16], rule[128];
    unsigned functions = 0u, checked = 0u, rows = 0u;
    while (fscanf(records, "%255s %64s %64s %64s %u %u %15s %127s", name, hash, compiler, checker, &functions, &checked, verdict, rule) == 8)
    {
        check(same(compiler, producer) && same(checker, tool), "producer and checker identity");
        unsigned i = 0u;
        while (i < BUSTER_C2_UNITS && !same(name, inputs[i].name))
        {
            i += 1u;
        }
        check(i < BUSTER_C2_UNITS && !inputs[i].seen && same(hash, inputs[i].hash), "one checker record per matching input");
        inputs[i].seen = true;
        rows += 1u;
        *total += functions;
        *followed += checked;
        if (same(verdict, "fail"))
        {
            check(same(target, name) && !same(rule, "-"), "checker rejection of selected object");
            strcpy(first, rule);
        }
    }
    check(feof(records) && pclose(records) == 0 && rows == BUSTER_C2_UNITS, "complete JSONL");
}

int main(int argc, char** argv)
{
    row = argc > 1 ? argv[1] : "usage";
    check(argc == 4, "pair ID RUN_DIRECTORY CHECKER_SHA256");
    check(setenv("LC_ALL", "C", 1) == 0 && strlen(argv[3]) == 64u, "locale and checker digest");
    const bool base = same(row, "base");
    char target[256] = "-", hash[65] = "-", compiler[65], records[65], rule[128] = "-";
    if (!base)
    {
        target_name(target);
    }
    FILE* const clean = read_file("clean.sha256");
    check(chdir(argv[2]) == 0, "row directory");
    const bool changed = verify_inputs(clean, target, hash);
    FILE* const digests = pipe_from("sha256sum gate/buster-wf-cc checker.jsonl");
    check(fscanf(digests, "%64s %*s %64s %*s", compiler, records) == 2 && pclose(digests) == 0, "file digests");
    const bool gate = verify_gates(target);
    unsigned functions = 0u, followed = 0u, hits = 0u;
    verify_checks(target, compiler, argv[3], rule, &functions, &followed);
    const bool checker = !same(rule, "-");
    if (!base)
    {
        hits = count_hits("replay/c2.hits");
        check(get_number("gates.rc") == (unsigned)gate && get_number("checker.rc") == (unsigned)checker, "exit status");
        FILE* const replay = pipe_from("sha256sum replay/sample.o");
        char sample[65];
        check(fscanf(replay, "%64s %*s", sample) == 1 && pclose(replay) == 0 && same(hash, sample), "byte-identical replay");
    }
    printf("%s\t%s\t%u\t%u\t%u\t%u\t%s\t%u\t%u\t%s\t%s\t%s\n", row, target, hits, (unsigned)changed,
           (unsigned)gate, (unsigned)checker, rule, functions, followed, hash, compiler, records);
    return 0;
}
