// probe_sum.c LOG...: sums the probe's logs (c_direct_probe.c's lines) over the units that compiled on the direct path
// (their `U unit ok=1`); a unit that left (ok=0) is counted apart and its lines dropped.
//
//   clang -O2 -o probe_sum probe_sum.c && ./probe_sum DIR/*.log
//
// Prints: the units by group (the input's path), the bodies by kind; every key of the `U` lines summed by kind; of the
// `B` lines, each key's sum and how many bodies have it non-zero, by kind; the `S`, `W`, `C` and `L` lines counted by
// their class (the columns that say what changed, not which entry).
#define _GNU_SOURCE
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_KEYS 512
#define MAX_CLASSES 4096
#define MAX_LINES 1000000

typedef struct Sum Sum;
struct Sum
{
    char key[96];
    unsigned long long total;
    unsigned long long nonzero;
};

typedef struct Table Table;
struct Table
{
    Sum sums[MAX_KEYS];
    unsigned count;
};

typedef struct Class Class;
struct Class
{
    char text[400];
    unsigned long long count;
    char example[200];
};

static Table u_tables[5];  // U lines: place, check, deferred, unit, lea
static Table b_tables[3];  // B lines by kind
static Class classes[MAX_CLASSES];
static unsigned class_count;

static Sum* table_find(Table* t, const char* key)
{
    Sum* found = NULL;
    for (unsigned i = 0; i < t->count && found == NULL; i += 1)
    {
        found = strcmp(t->sums[i].key, key) == 0 ? &t->sums[i] : NULL;
    }
    if (found == NULL && t->count < MAX_KEYS)
    {
        found = &t->sums[t->count++];
        snprintf(found->key, sizeof(found->key), "%s", key);
    }
    return found;
}

// Adds each numeric key=value of the tab-separated fields from `from` on; a value a/b/c/d adds its parts as key.0 ...
static void table_add(Table* t, char** fields, unsigned count, unsigned from)
{
    for (unsigned i = from; i < count; i += 1)
    {
        char* eq = strchr(fields[i], '=');
        if (eq == NULL) { continue; }
        *eq = '\0';
        const char* value = eq + 1;
        if (strchr(value, '/') != NULL)
        {
            unsigned part = 0;
            char* save = NULL;
            char copy[128];
            snprintf(copy, sizeof(copy), "%s", value);
            for (char* tok = strtok_r(copy, "/", &save); tok != NULL; tok = strtok_r(NULL, "/", &save), part += 1)
            {
                char key[128];
                snprintf(key, sizeof(key), "%s.%u", fields[i], part);
                Sum* s = table_find(t, key);
                const unsigned long long v = strtoull(tok, NULL, 10);
                s->total += v;
                s->nonzero += v != 0;
            }
        }
        else if (value[0] >= '0' && value[0] <= '9')
        {
            Sum* s = table_find(t, fields[i]);
            const unsigned long long v = strtoull(value, NULL, 10);
            s->total += v;
            s->nonzero += v != 0;
        }
        *eq = '=';
    }
}

static void class_add(const char* text, const char* example)
{
    Class* found = NULL;
    for (unsigned i = 0; i < class_count && found == NULL; i += 1)
    {
        found = strcmp(classes[i].text, text) == 0 ? &classes[i] : NULL;
    }
    if (found == NULL && class_count < MAX_CLASSES)
    {
        found = &classes[class_count++];
        snprintf(found->text, sizeof(found->text), "%s", text);
        snprintf(found->example, sizeof(found->example), "%s", example);
    }
    if (found != NULL) { found->count += 1; }
}

static unsigned split(char* line, char** fields, unsigned cap)
{
    unsigned n = 0;
    char* save = NULL;
    for (char* tok = strtok_r(line, "\t\n", &save); tok != NULL && n < cap; tok = strtok_r(NULL, "\t\n", &save))
    {
        fields[n++] = tok;
    }
    return n;
}

static const char* group_of(const char* path)
{
    return strstr(path, "/c-testsuite/") != NULL ? "c-testsuite" : strstr(path, "/lua") != NULL ? "lua" : strstr(path, "/musl/") != NULL ? "musl" :
           strstr(path, "/sqlite/") != NULL ? "sqlite" : strstr(path, "/tests/") != NULL ? "tests" : "other";
}

// A unit's lines, kept until its `U unit` line says whether it compiled.
static char* unit_lines[MAX_LINES];
static unsigned unit_line_count;
static char unit_path[4096];

typedef struct Group Group;
struct Group
{
    const char* name;
    unsigned long long units;
    unsigned long long left;
    unsigned long long bodies[3];
    unsigned long long tokens[3];
};
static Group groups[6] = { { "tests" }, { "c-testsuite" }, { "lua" }, { "musl" }, { "sqlite" }, { "other" } };

// The deferred bodies' order (R and D lines): today's cursor over the tasks' indices, replayed from what each body
// readied, against rounds (all that are ready, in index order, then all that they readied, ...).
#define MAX_TASKS 4096
static unsigned ready_initial[MAX_TASKS];
static unsigned ready_initial_count;
static unsigned done_order[MAX_TASKS];
static unsigned done_count;
static unsigned readied[MAX_TASKS][64];
static unsigned readied_count[MAX_TASKS];
static unsigned long long order_units;          // units with a deferred body
static unsigned long long order_replay_wrong;   // the replay of the cursor isn't the order seen (the probe's own check)
static unsigned long long order_rounds_differ;  // rounds give another order
static unsigned long long order_chained_units;  // a deferred body readied another
static unsigned long long order_rounds_max;

static unsigned parse_list(const char* text, unsigned* out, unsigned cap)
{
    unsigned n = 0;
    const char* c = text;
    while (*c != '\0' && n < cap)
    {
        char* end = NULL;
        const unsigned long v = strtoul(c, &end, 10);
        if (end == c) { break; }
        out[n++] = (unsigned)v;
        c = *end == ',' ? end + 1 : end;
    }
    return n;
}

static void order_check(void)
{
    if (done_count == 0) { return; }
    order_units += 1;
    static unsigned char ready[MAX_TASKS];
    static unsigned char seen[MAX_TASKS];
    static unsigned replay[MAX_TASKS];
    static unsigned rounds[MAX_TASKS];
    memset(ready, 0, sizeof(ready));
    bool chained = false;
    for (unsigned i = 0; i < ready_initial_count; i += 1) { ready[ready_initial[i]] = 1; }
    // Today's cursor.
    unsigned cursor = 0;
    unsigned n = 0;
    for (;;)
    {
        unsigned pick = MAX_TASKS;
        for (unsigned i = cursor; i < MAX_TASKS && pick == MAX_TASKS; i += 1) { pick = ready[i] ? i : pick; }
        for (unsigned i = 0; i < cursor && pick == MAX_TASKS; i += 1) { pick = ready[i] ? i : pick; }
        if (pick == MAX_TASKS || n >= MAX_TASKS) { break; }
        ready[pick] = 0;
        replay[n++] = pick;
        cursor = (pick + 1) % MAX_TASKS;
        for (unsigned k = 0; k < readied_count[pick]; k += 1) { ready[readied[pick][k]] = 1; chained = true; }
    }
    // A task whose symbol was defined by then is skipped and has no D line: compare the compiled ones.
    unsigned m = 0;
    static unsigned replay_done[MAX_TASKS];
    static unsigned char compiled[MAX_TASKS];
    memset(compiled, 0, sizeof(compiled));
    for (unsigned i = 0; i < done_count; i += 1) { compiled[done_order[i]] = 1; }
    for (unsigned i = 0; i < n; i += 1) { if (compiled[replay[i]]) { replay_done[m++] = replay[i]; } }
    order_replay_wrong += m != done_count || memcmp(replay_done, done_order, done_count * sizeof(unsigned)) != 0;
    // Rounds.
    memset(seen, 0, sizeof(seen));
    memset(ready, 0, sizeof(ready));
    for (unsigned i = 0; i < ready_initial_count; i += 1) { ready[ready_initial[i]] = 1; }
    unsigned r = 0;
    unsigned depth = 0;
    for (;;)
    {
        static unsigned round[MAX_TASKS];
        unsigned count = 0;
        for (unsigned i = 0; i < MAX_TASKS; i += 1) { if (ready[i] && !seen[i]) { round[count++] = i; seen[i] = 1; } }
        if (count == 0) { break; }
        depth += 1;
        memset(ready, 0, sizeof(ready));
        for (unsigned i = 0; i < count; i += 1)
        {
            if (compiled[round[i]]) { rounds[r++] = round[i]; }
            for (unsigned k = 0; k < readied_count[round[i]]; k += 1) { ready[readied[round[i]][k]] = 1; }
        }
    }
    order_rounds_differ += r != done_count || memcmp(rounds, done_order, done_count * sizeof(unsigned)) != 0;
    order_chained_units += chained;
    order_rounds_max = depth > order_rounds_max ? depth : order_rounds_max;
}

static void unit_flush(void)
{
    // The last line is `U unit ...` where the unit ended.
    bool ok = false;
    for (unsigned i = 0; i < unit_line_count; i += 1)
    {
        if (strncmp(unit_lines[i], "U\tunit\tok=1", 11) == 0) { ok = true; }
    }
    Group* g = NULL;
    const char* name = group_of(unit_path);
    for (unsigned i = 0; i < 6; i += 1) { g = strcmp(groups[i].name, name) == 0 ? &groups[i] : g; }
    if (unit_line_count != 0)
    {
        g->units += ok;
        g->left += !ok;
    }
    ready_initial_count = 0;
    done_count = 0;
    memset(readied_count, 0, sizeof(readied_count));
    for (unsigned i = 0; ok && i < unit_line_count; i += 1)
    {
        if (unit_lines[i][0] == 'R' && unit_lines[i][1] == '\t')
        {
            const char* list = strchr(unit_lines[i] + 2, '\t');
            ready_initial_count = list != NULL ? parse_list(list + 1, ready_initial, MAX_TASKS) : 0u;
        }
        else if (unit_lines[i][0] == 'D' && unit_lines[i][1] == '\t')
        {
            const unsigned task = (unsigned)strtoul(unit_lines[i] + 2, NULL, 10);
            const char* list = strchr(unit_lines[i] + 2, '\t');
            if (task < MAX_TASKS && done_count < MAX_TASKS)
            {
                done_order[done_count++] = task;
                readied_count[task] = list != NULL ? parse_list(list + 1, readied[task], 64) : 0u;
            }
        }
    }
    if (ok) { order_check(); }
    for (unsigned i = 0; ok && i < unit_line_count; i += 1)
    {
        char* fields[128];
        char example[200];
        snprintf(example, sizeof(example), "%s: %.150s", strrchr(unit_path, '/') != NULL ? strrchr(unit_path, '/') + 1 : unit_path, unit_lines[i]);
        for (char* c = example; *c != '\0'; c += 1) { *c = *c == '\t' ? ' ' : *c == '\n' ? '\0' : *c; }
        const unsigned n = split(unit_lines[i], fields, 128);
        if (n == 0) { continue; }
        char text[400];
        if (fields[0][0] == 'U' && n > 1)
        {
            const unsigned k = strcmp(fields[1], "place") == 0 ? 0u : strcmp(fields[1], "check") == 0 ? 1u : strcmp(fields[1], "deferred") == 0 ? 2u :
                               strcmp(fields[1], "lea") == 0 ? 4u : 3u;
            table_add(&u_tables[k], fields, n, 2);
        }
        else if (fields[0][0] == 'B' && n > 4)
        {
            const unsigned k = (unsigned)atoi(fields[2]);
            if (k < 3)
            {
                table_add(&b_tables[k], fields, n, 4);
                g->bodies[k] += 1;
                const char* t = strstr(example, "tokens=");
                g->tokens[k] += t != NULL ? strtoull(t + 7, NULL, 10) : 0u;
            }
        }
        else if (fields[0][0] == 'S' && n > 6)
        {
            // where, entry kind, symbol kind, fields, the signature's class
            snprintf(text, sizeof(text), "S %s %s %s %s %s", fields[1], fields[3], fields[5], fields[6], n > 13 ? fields[13] : "");
            class_add(text, example);
        }
        else if (fields[0][0] == 'W' && n > 5)
        {
            // kind, sym or type, own or other, fields
            if (strcmp(fields[3], "sym") == 0) { snprintf(text, sizeof(text), "W kind=%s sym %s %s", fields[2], fields[5], fields[6]); }
            else { snprintf(text, sizeof(text), "W kind=%s type %s %s", fields[2], fields[5], fields[6]); }
            class_add(text, example);
        }
        else if (fields[0][0] == 'C' && n > 2)
        {
            snprintf(text, sizeof(text), "C %s", fields[2]);
            class_add(text, example);
        }
        else if (fields[0][0] == 'L' && n > 4)
        {
            snprintf(text, sizeof(text), "L kind=%s %s", fields[2], fields[4]);
            class_add(text, example);
        }
    }
    for (unsigned i = 0; i < unit_line_count; i += 1) { free(unit_lines[i]); }
    unit_line_count = 0;
}

static void table_print(const char* title, const Table* t, bool nonzero)
{
    printf("%s\n", title);
    for (unsigned i = 0; i < t->count; i += 1)
    {
        if (nonzero) { printf("  %-28s %14llu  bodies %llu\n", t->sums[i].key, t->sums[i].total, t->sums[i].nonzero); }
        else { printf("  %-28s %14llu\n", t->sums[i].key, t->sums[i].total); }
    }
}

static int class_order(const void* a, const void* b)
{
    const Class* x = a;
    const Class* y = b;
    const int by_letter = x->text[0] - y->text[0];
    return by_letter != 0 ? by_letter : (y->count > x->count) - (y->count < x->count);
}

int main(int argc, char** argv)
{
    static char line[1 << 16];
    for (int a = 1; a < argc; a += 1)
    {
        FILE* f = fopen(argv[a], "r");
        if (f == NULL) { continue; }
        while (fgets(line, sizeof(line), f) != NULL)
        {
            if (strncmp(line, "#unit ", 6) == 0)
            {
                unit_flush();
                snprintf(unit_path, sizeof(unit_path), "%s", line + 6);
                unit_path[strcspn(unit_path, "\n")] = '\0';
            }
            else if (unit_line_count < MAX_LINES)
            {
                unit_lines[unit_line_count++] = strdup(line);
            }
        }
        unit_flush();
        fclose(f);
    }
    printf("units (ok: compiled on the direct path; left: the generator left), bodies and their tokens by kind (place, check, deferred)\n");
    for (unsigned i = 0; i < 6; i += 1)
    {
        const Group* g = groups + i;
        if (g->units + g->left == 0) { continue; }
        printf("  %-12s ok %6llu  left %5llu  bodies %8llu %6llu %6llu  tokens %10llu %8llu %8llu\n", g->name, g->units, g->left, g->bodies[0], g->bodies[1],
               g->bodies[2], g->tokens[0], g->tokens[1], g->tokens[2]);
    }
    table_print("U place", &u_tables[0], false);
    table_print("U check", &u_tables[1], false);
    table_print("U deferred", &u_tables[2], false);
    table_print("U unit", &u_tables[3], false);
    table_print("U lea (x86_lea_sym's choices a section made, without PIC)", &u_tables[4], false);
    table_print("B place (sum, bodies with it non-zero)", &b_tables[0], true);
    table_print("B check", &b_tables[1], true);
    table_print("B deferred", &b_tables[2], true);
    printf("deferred order: units %llu, a deferred body readied another in %llu, the cursor's replay wrong in %llu, rounds differ in %llu, rounds at most %llu\n",
           order_units, order_chained_units, order_replay_wrong, order_rounds_differ, order_rounds_max);
    qsort(classes, class_count, sizeof(Class), class_order);
    printf("classes (count, class, first example)\n");
    for (unsigned i = 0; i < class_count; i += 1)
    {
        printf("  %8llu  %s\n            e.g. %s\n", classes[i].count, classes[i].text, classes[i].example);
    }
    return 0;
}
