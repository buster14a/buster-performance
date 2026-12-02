// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Uses the producer/reader's common BMF, plan and ELF validation routines.
#define BUSTER_PROGRAM_CAPTURE
#include "programs.c"
#include <time.h>

#define CAPTURE_OBJECTS 35
#define CAPTURE_COMMAND 192

typedef enum
{
    CAPTURE_COMPLETE,
    CAPTURE_UNSUPPORTED,
    CAPTURE_INVALID,
    CAPTURE_INCOMPLETE,
    CAPTURE_NOT_MEASURED,
    CAPTURE_NOT_SELECTED
} CaptureStatus;

static const char *const capture_status_names[] = {
    "complete", "unsupported", "invalid", "incomplete", "not_measured", "not_selected"
};

typedef struct
{
    const char *base;
    const char *candidate;
    const char *clang;
    const char *base_revision;
    const char *candidate_revision;
    const char *output;
    const char *lua;
    const char *sqlite;
    const char *speedtest;
    const char *scripts;
    const char *plan_path;
    const char *profile;
    const char *recipe;
    const char *host;
    const char *fixtures;
    bool degrade;
    bool diagnostic;
    uint64_t budget_ms;
    uint64_t started;
    uint64_t deadline;
    size_t rounds;
    char compiler_hash[3][65];
    char harness[65];
    char toolchain[65];
    char resource_directory[4096];
    ProgramPlan plan;
} Capture;

typedef struct
{
    const char *name;
    char source[4096];
    bool common;
} Input;

typedef struct
{
    uint64_t metrics[BUSTER_PROGRAM_METRICS];
    bool available[BUSTER_PROGRAM_METRICS];
    uint64_t compile_ns;
    char hashes[BUSTER_PROGRAM_LAYOUTS][65];
} Product;

typedef struct
{
    size_t index;
    size_t count;
    size_t layouts;
    const char *reason;
    char directory[4096];
    char run_input[4096];
    char workload[65];
    char configuration[65];
    Input input[CAPTURE_OBJECTS];
    Product products[3];
    size_t order[BUSTER_PROGRAM_LAYOUTS][CAPTURE_OBJECTS];
} Workload;

typedef struct
{
    const char *items[CAPTURE_COMMAND];
    size_t count;
} Command;

static const char *const capture_sides[] = {"main", "head", "clang"};
static const char *const capture_lua_sources[] = {
    "lua", "lvm", "lapi", "lcode", "lctype", "ldebug", "ldo", "ldump", "lfunc", "lgc",
    "llex", "lmem", "lobject", "lopcodes", "lparser", "lstate", "lstring", "ltable", "ltm",
    "lundump", "lzio", "lauxlib", "lbaselib", "lcorolib", "ldblib", "liolib", "lmathlib",
    "loadlib", "loslib", "lstrlib", "ltablib", "lutf8lib", "linit"
};
static const char *const capture_lua_headers[] = {
    "lapi", "lauxlib", "lcode", "lctype", "ldebug", "ldo", "lfunc", "lgc", "ljumptab", "llex",
    "llimits", "lmem", "lobject", "lopcodes", "lopnames", "lparser", "lprefix", "lstate", "lstring",
    "ltable", "ltm", "lua", "luaconf", "lualib", "lundump", "lvm", "lzio"
};
static const char *const capture_sqlite_flags[] = {
    "-DSQLITE_OMIT_LOAD_EXTENSION", "-DSQLITE_THREADSAFE=0", "-DSQLITE_ENABLE_MEMSYS5", "-DSQLITE_ENABLE_RTREE"
};
static const char *const capture_sqlite_run[] = {
    "--shrink-memory", "--reprepare", "--stats", "--journal", "wal", "--size", "5",
    "--heap", "40000000", "64", "--testset", "mix1"
};

static uint64_t capture_now(void)
{
    struct timespec time = {0};
    clock_gettime(CLOCK_MONOTONIC, &time);
    return (uint64_t)time.tv_sec * 1000000000 + (uint64_t)time.tv_nsec;
}

static bool capture_path(char output[4096], const char *directory, const char *name)
{
    int count = snprintf(output, 4096, "%s/%s", directory, name);
    return count >= 0 && count < 4096;
}

static bool capture_hash(const char *path, char digest[65])
{
    int fd = open(path, O_RDONLY | O_CLOEXEC);
    PerfSha256 hash = perf_sha256_start();
    bool valid = fd >= 0;
    bool done = false;
    while (valid && !done)
    {
        unsigned char buffer[65536];
        ssize_t size = read(fd, buffer, sizeof(buffer));
        if (size > 0)
        {
            valid = perf_sha256_add(&hash, (PerfBytes){.data = buffer, .size = (size_t)size});
        }
        else
        {
            done = size == 0;
            valid = done || errno == EINTR;
        }
    }
    if (fd >= 0)
    {
        valid = close(fd) == 0 && valid;
    }
    if (valid)
    {
        perf_sha256_finish(&hash, digest);
    }
    return valid;
}

static void capture_add(Command *command, const char *argument)
{
    if (command->count + 1 >= CAPTURE_COMMAND)
    {
        abort();
    }
    command->items[command->count++] = argument;
}

// Every child gets its own process group. On deadline, stop the command and its descendants.
static int capture_run(const Capture *capture, const char *directory, const Command *command,
                       const char *name, bool semantic, uint64_t *elapsed)
{
    char output[4096];
    char errors[4096];
    char log[4096];
    char error_name[128];
    snprintf(error_name, sizeof(error_name), "%s.stderr", name);
    uint64_t started = capture_now();
    int status = 124;
    bool valid = started < capture->deadline && capture_path(output, directory, name) &&
        capture_path(errors, directory, error_name) && capture_path(log, directory, "commands.jsonl");
    FILE *file = valid ? fopen(log, "a") : NULL;
    if (file != NULL)
    {
        fputs("{\"argv\":[", file);
        for (size_t i = 0; i < command->count; ++i)
        {
            if (i != 0)
            {
                fputc(',', file);
            }
            programs_string(file, perf_literal(command->items[i]));
        }
        fputs("],\"output\":", file);
        programs_string(file, perf_literal(name));
        fputs("}\n", file);
        valid = fclose(file) == 0;
    }
    else
    {
        valid = false;
    }

    pid_t pid = valid ? fork() : -1;
    if (pid == 0)
    {
        if (setpgid(0, 0) != 0)
        {
            _exit(125);
        }
        int out = open(output, O_WRONLY | O_CREAT | O_EXCL, 0600);
        int err = semantic ? open(errors, O_WRONLY | O_CREAT | O_EXCL, 0600) : out;
        if (out < 0 || err < 0 || dup2(out, STDOUT_FILENO) < 0 || dup2(err, STDERR_FILENO) < 0)
        {
            _exit(125);
        }
        close(out);
        if (err != out)
        {
            close(err);
        }
        execv(command->items[0], (char *const *)command->items);
        _exit(126);
    }
    if (pid > 0)
    {
        (void)setpgid(pid, pid);
        int result = 0;
        bool finished = false;
        while (!finished && capture_now() < capture->deadline)
        {
            pid_t waited = waitpid(pid, &result, WNOHANG);
            if (waited == pid)
            {
                status = WIFEXITED(result) ? WEXITSTATUS(result) : 128 + WTERMSIG(result);
                finished = true;
            }
            else if (waited < 0 && errno != EINTR)
            {
                finished = true;
                status = 125;
            }
            else
            {
                // waitpid cannot use a monotonic deadline. Poll at short intervals.
                struct timespec pause = {.tv_nsec = elapsed == NULL ? 1000000 : 100000};
                nanosleep(&pause, NULL);
            }
        }
        if (!finished)
        {
            kill(-pid, SIGKILL);
            kill(pid, SIGKILL);
            while (waitpid(pid, &result, 0) < 0 && errno == EINTR)
            {
            }
        }
    }
    else if (capture_now() < capture->deadline)
    {
        status = 125;
    }
    if (elapsed != NULL)
    {
        *elapsed += capture_now() - started;
    }
    return status;
}

static bool capture_input(Workload *work, const char *name, const char *directory, const char *source, bool common)
{
    Input *input = &work->input[work->count++];
    input->name = name;
    input->common = common;
    return capture_path(input->source, directory, source);
}

static bool capture_hash_line(FILE *file, const char *path, const char *name, const char *expected)
{
    char hash[65];
    bool valid = capture_hash(path, hash) && (expected == NULL || strcmp(hash, expected) == 0);
    if (valid)
    {
        valid = fprintf(file, "%s\t%s\n", name, hash) > 0;
    }
    return valid;
}

static void capture_order(Workload *work)
{
    // Put the first two TUs around different sets of intervening objects.
    // The consumer independently verifies the linked relative ELF offsets.
    for (size_t i = 0; i < work->count; ++i)
    {
        work->order[0][i] = i;
        work->order[1][i] = work->count - i - 1;
        work->order[2][i] = i == 0 ? 0 : i + 1 == work->count ? 1 : i + 1;
        work->order[3][i] = i == 0 ? 1 : i + 1 == work->count ? 0 : i + 1;
    }
}

static bool capture_workload(const Capture *capture, Workload *work)
{
    char path[4096];
    char source[80];
    bool valid = capture_path(path, work->directory, "inputs.tsv");
    FILE *inputs = valid ? fopen(path, "w") : NULL;
    valid = inputs != NULL;
    if (valid && work->index < 5)
    {
        snprintf(source, sizeof(source), "%s.c", programs_cases[work->index]);
        valid = capture_input(work, "driver.o", capture->fixtures, "driver.c", true) &&
            capture_input(work, "kernel.o", capture->fixtures, source, false) &&
            capture_input(work, "padding.o", capture->fixtures, "padding.c", true);
        if (valid && work->index == 3)
        {
            valid = capture_input(work, "step.o", capture->fixtures, "step.c", false) &&
                capture_path(path, capture->fixtures, "calls.h") && capture_hash_line(inputs, path, "calls.h", NULL);
        }
    }
    else if (valid && work->index == 5)
    {
        valid = capture->lua != NULL && capture->scripts != NULL &&
            capture_path(work->run_input, capture->scripts, "arithmetic.lua") &&
            capture_hash_line(inputs, work->run_input, "arithmetic.lua", NULL);
        for (size_t i = 0; valid && i < sizeof(capture_lua_sources) / sizeof(*capture_lua_sources); ++i)
        {
            snprintf(source, sizeof(source), "%s.c", capture_lua_sources[i]);
            valid = capture_input(work, capture_lua_sources[i], capture->lua, source, false);
        }
        for (size_t i = 0; valid && i < sizeof(capture_lua_headers) / sizeof(*capture_lua_headers); ++i)
        {
            snprintf(source, sizeof(source), "%s.h", capture_lua_headers[i]);
            valid = capture_path(path, capture->lua, source) && capture_hash_line(inputs, path, source, NULL);
        }
        valid = valid && capture_input(work, "padding.o", capture->fixtures, "padding.c", true);
    }
    else if (valid)
    {
        valid = capture->sqlite != NULL && capture->speedtest != NULL &&
            capture_input(work, "driver.o", capture->fixtures, "sqlite-reset.c", true) &&
            capture_input(work, "sqlite3.o", capture->sqlite, "sqlite3.c", false) &&
            capture_input(work, "speedtest1.o", capture->speedtest, "speedtest1.c", false) &&
            capture_path(work->run_input, work->directory, "speedtest.db") &&
            capture_path(path, capture->sqlite, "sqlite3.h") && capture_hash_line(inputs, path, "sqlite3.h", NULL);
    }
    for (size_t i = 0; valid && i < work->count; ++i)
    {
        const char *expected = NULL;
        if (work->index == 6 && i == 1)
        {
            expected = "0a409f1633283fa31a9126b11fbfd64a1991c5d30defad07e5745d4667f5e23d";
        }
        if (work->index == 6 && i == 2)
        {
            expected = "b5eaf4bbcbb320fd8eb3f3e6c4cd5f51a64dd0cd70efe969634d1785e3419675";
        }
        valid = capture_hash_line(inputs, work->input[i].source, work->input[i].name, expected);
    }
    if (inputs != NULL)
    {
        valid = fclose(inputs) == 0 && valid;
    }
    valid = valid && capture_path(path, work->directory, "inputs.tsv") && capture_hash(path, work->workload);
    capture_order(work);
    return valid;
}

static void capture_object_name(char name[80], const Workload *work, size_t side, size_t object)
{
    // Every actual link uses the same shared object file in these positions.
    snprintf(name, 80, "%s-object-%zu", capture_sides[work->input[object].common ? 2 : side], object);
}

static uint64_t capture_field(const char *text, const char *prefix, const char *field)
{
    const char *line = strstr(text, prefix);
    char key[64];
    snprintf(key, sizeof(key), "\t%s=", field);
    const char *value = line != NULL ? strstr(line, key) : NULL;
    const char *end = line != NULL ? strchr(line, '\n') : NULL;
    uint64_t number = UINT64_MAX;
    if (value != NULL && end != NULL && value < end)
    {
        value += strlen(key);
        const char *limit = value + strspn(value, "0123456789");
        if (*limit == '\t' || limit == end)
        {
            if (!perf_uint64((PerfBytes){.data = (const unsigned char *)value, .size = (size_t)(limit - value)}, &number))
            {
                number = UINT64_MAX;
            }
        }
    }
    return number;
}

static CaptureStatus capture_counters(Workload *work, const char *name, Product *product)
{
    char path[4096];
    PerfBuffer bytes = {0};
    CaptureStatus status = CAPTURE_INVALID;
    if (capture_path(path, work->directory, name) && perf_read_file(path, &bytes) && perf_buffer_byte(&bytes, 0))
    {
        const char *text = (const char *)bytes.data;
        const char *tier = "tier1\tfunctions=";
        const char *line = strstr(text, tier);
        uint64_t functions = 0;
        bool valid = line != NULL &&
            perf_uint64((PerfBytes){.data = (const unsigned char *)line + strlen(tier), .size = strspn(line + strlen(tier), "0123456789")}, &functions) &&
            capture_field(text, tier, "requested") == functions &&
            capture_field(text, tier, "compiled") == functions &&
            capture_field(text, tier, "fallbacks") == 0 &&
            capture_field(text, tier, "unsupported") == 0 &&
            capture_field(text, tier, "resource_failures") == 0 &&
            capture_field(text, tier, "internal_failures") == 0;
        status = valid ? CAPTURE_COMPLETE : CAPTURE_UNSUPPORTED;
        for (size_t i = 1; valid && i <= 6; ++i)
        {
            uint64_t value = i == 6 ? capture_field(text, "helpers\tunits=", "helper") :
                capture_field(text, tier, programs_metrics[i]);
            bool present = value != UINT64_MAX && product->metrics[i] <= UINT64_MAX - value;
            product->available[i] = product->available[i] && present;
            if (present)
            {
                product->metrics[i] += value;
            }
        }
    }
    free(bytes.data);
    return status;
}

static CaptureStatus capture_compile(const Capture *capture, Workload *work, size_t side, size_t object)
{
    const Input *input = &work->input[object];
    Product *product = &work->products[side];
    char name[80];
    char path[4096];
    char log[100];
    bool clang = side == 2;
    bool override = capture->degrade && side == 1 && work->index == 4;
    capture_object_name(name, work, side, object);
    snprintf(log, sizeof(log), "%s.compile", name);
    CaptureStatus status = CAPTURE_INVALID;
    bool valid = capture_path(path, work->directory, name);
    if (valid && (!input->common || clang))
    {
        Command command = {0};
        capture_add(&command, clang ? capture->clang : side == 0 ? capture->base : capture->candidate);
        capture_add(&command, clang ? "-O0" : "--tier1");
        capture_add(&command, "-fno-asynchronous-unwind-tables");
        // SQLite's and Lua's own headers are consulted on all three sides.
        if (work->index == 5 && !input->common)
        {
            capture_add(&command, "-std=gnu99");
            capture_add(&command, "-DLUA_COMPAT_5_3");
            capture_add(&command, "-DLUA_USE_LINUX");
        }
        if (work->index == 6 && !input->common)
        {
            for (size_t i = 0; i < sizeof(capture_sqlite_flags) / sizeof(*capture_sqlite_flags); ++i)
            {
                capture_add(&command, capture_sqlite_flags[i]);
            }
            capture_add(&command, "-I");
            capture_add(&command, capture->sqlite);
        }
        if (!clang)
        {
            capture_add(&command, "--tier1-report");
            capture_add(&command, "--helper-report");
        }
        if (override)
        {
            capture_add(&command, "--helper-forms=atomic-access");
        }
        capture_add(&command, "-c");
        capture_add(&command, "-o");
        capture_add(&command, path);
        capture_add(&command, input->source);
        int result = capture_run(capture, work->directory, &command, log, false, input->common ? NULL : &product->compile_ns);
        status = result == 0 ? CAPTURE_COMPLETE : result == 124 ? CAPTURE_INCOMPLETE : CAPTURE_INVALID;
        if (status == CAPTURE_COMPLETE && !clang)
        {
            status = capture_counters(work, log, product);
        }
    }
    else if (valid)
    {
        status = CAPTURE_COMPLETE;
    }
    if (status == CAPTURE_COMPLETE && !clang)
    {
        PerfBuffer bytes = {0};
        uint64_t size = 0;
        valid = perf_read_file(path, &bytes) && programs_object_size(perf_buffer_bytes(&bytes), &size);
        free(bytes.data);
        if (valid)
        {
            product->metrics[0] += size;
            product->metrics[7] += input->common ? 0 : size;
        }
        else
        {
            status = CAPTURE_INVALID;
        }
    }
    return status;
}

static void capture_binary_name(char name[80], size_t side, size_t layout)
{
    snprintf(name, 80, "%s-binary-%zu", capture_sides[side], layout);
}

static CaptureStatus capture_link(const Capture *capture, Workload *work, size_t side, size_t layout)
{
    char binary[80];
    char path[4096];
    char objects[CAPTURE_OBJECTS][4096];
    char log[100];
    capture_binary_name(binary, side, layout);
    snprintf(log, sizeof(log), "%s.link", binary);
    Command command = {0};
    capture_add(&command, capture->clang);
    capture_add(&command, "--ld-path=/usr/bin/ld.bfd");
    capture_add(&command, "-no-pie");
    capture_add(&command, "-o");
    capture_add(&command, path);
    if (work->index == 6)
    {
        capture_add(&command, "-Wl,--wrap=main");
    }
    bool valid = capture_path(path, work->directory, binary);
    for (size_t i = 0; valid && i < work->count; ++i)
    {
        size_t object = work->order[layout][i];
        char name[80];
        capture_object_name(name, work, side, object);
        valid = capture_path(objects[i], work->directory, name);
        capture_add(&command, objects[i]);
    }
    capture_add(&command, "-lm");
    capture_add(&command, "-ldl");
    Product *product = &work->products[side];
    int result = valid ? capture_run(capture, work->directory, &command, log, false, layout == 0 ? &product->compile_ns : NULL) : 1;
    return result == 124 ? CAPTURE_INCOMPLETE : result == 0 && capture_hash(path, product->hashes[layout]) ? CAPTURE_COMPLETE : CAPTURE_INVALID;
}

static void capture_workload_arguments(Command *command, const Workload *work, bool verify)
{
    if (work->index == 6)
    {
        for (size_t i = 0; i < sizeof(capture_sqlite_run) / sizeof(*capture_sqlite_run); ++i)
        {
            capture_add(command, capture_sqlite_run[i]);
        }
        if (verify)
        {
            capture_add(command, "--verify");
        }
    }
    if (work->index >= 5)
    {
        capture_add(command, work->run_input);
    }
}

static bool capture_bytes(const char *directory, const char *name, PerfBuffer *data)
{
    char path[4096];
    return capture_path(path, directory, name) && perf_read_file(path, data);
}

static bool capture_oracle_output(const Workload *work, const char *raw, const char *output)
{
    PerfBuffer buffer = {0};
    bool valid = capture_bytes(work->directory, raw, &buffer) && buffer.size > 0;
    PerfBytes content = perf_buffer_bytes(&buffer);
    if (valid && work->index == 6)
    {
        static const char prefix[] = "Verification Hash:";
        size_t matches = 0;
        for (size_t start = 0; start < buffer.size; )
        {
            const unsigned char *line = buffer.data + start;
            const unsigned char *end = memchr(line, '\n', buffer.size - start);
            size_t length = end == NULL ? buffer.size - start : (size_t)(end - line);
            if (length > sizeof(prefix) && memcmp(line, prefix, sizeof(prefix) - 1) == 0)
            {
                ++matches;
                content = (PerfBytes){.data = line, .size = length};
            }
            start += end != NULL ? length + 1 : length;
        }
        valid = matches == 1;
    }
    char path[4096];
    valid = valid && capture_path(path, work->directory, output) && programs_write_file(path, content);
    free(buffer.data);
    return valid;
}

static CaptureStatus capture_check(const Capture *capture, const Workload *work, size_t side, size_t layout)
{
    char binary[80];
    char raw[120];
    char output[120];
    char path[4096];
    capture_binary_name(binary, side, layout);
    snprintf(raw, sizeof(raw), "%s.stdout", binary);
    snprintf(output, sizeof(output), "%s.output", binary);
    Command command = {0};
    capture_add(&command, path);
    capture_workload_arguments(&command, work, true);
    int status = capture_path(path, work->directory, binary) ?
        capture_run(capture, work->directory, &command, raw, true, NULL) : 1;
    bool valid = status == 0 && capture_oracle_output(work, raw, output);
    if (valid && side != 2)
    {
        PerfBuffer expected = {0};
        PerfBuffer actual = {0};
        valid = capture_bytes(work->directory, "clang-binary-0.output", &expected) &&
            capture_bytes(work->directory, output, &actual) &&
            perf_bytes_equal(perf_buffer_bytes(&expected), perf_buffer_bytes(&actual));
        free(expected.data);
        free(actual.data);
    }
    return valid ? CAPTURE_COMPLETE : status == 124 ? CAPTURE_INCOMPLETE : CAPTURE_INVALID;
}

static CaptureStatus capture_time(const Capture *capture, const Workload *work)
{
    Command command = {0};
    char rounds[16];
    char paths[BUSTER_PROGRAM_LAYOUTS][PAIRED_ROLES][4096];
    snprintf(rounds, sizeof(rounds), "%zu", capture->rounds);
    capture_add(&command, capture->base);
    capture_add(&command, "time-runs");
    capture_add(&command, "--runs");
    capture_add(&command, rounds);
    capture_add(&command, "--warmups");
    capture_add(&command, "1");
    // The paired v2 protocol explicitly labels every observation's copy.
    // A single exact file copy per slot adds no relative-layout units.
    capture_add(&command, "--copies");
    capture_add(&command, "1");
    bool valid = true;
    for (size_t layout = 0; valid && layout < work->layouts; ++layout)
    {
        for (size_t role = 0; valid && role < PAIRED_ROLES; ++role)
        {
            char name[80];
            capture_binary_name(name, role == 1 ? 1 : 0, layout);
            valid = capture_path(paths[layout][role], work->directory, name);
            capture_add(&command, "--build");
            capture_add(&command, paired_roles[role]);
            capture_add(&command, paths[layout][role]);
        }
    }
    capture_add(&command, "--list");
    capture_workload_arguments(&command, work, false);
    int result = valid ? capture_run(capture, work->directory, &command, "observations.txt", false, NULL) : 1;
    return result == 0 ? CAPTURE_COMPLETE : result == 124 ? CAPTURE_INCOMPLETE : CAPTURE_INVALID;
}

static void capture_record_header(FILE *file, const Capture *capture, const char *id, bool complete)
{
    time_t now = time(NULL);
    struct tm utc = {0};
    char date[32] = {0};
    gmtime_r(&now, &utc);
    strftime(date, sizeof(date), "%Y-%m-%dT%H:%M:%SZ", &utc);
    fprintf(file, "{\"format\":\"buster-benchmark\",\"version\":1,\"id\":\"%s\",\"kind\":\"%s\",\"status\":\"%s\","
        "\"recorded_at\":\"%s\",\"producer\":{\"name\":\"program-quality-capture\",\"version\":\"1\"},"
        "\"limitations\":[\"Timings are whole-program executions. Only declared relative link orders support an interval.\","
        "\"Diagnostic captures are imported evidence. Synthetic degradation cannot qualify a revision.\"],\"resources\":[",
        id, capture->diagnostic ? "imported" : "measured", complete ? "complete" : "partial", date);
}

static bool capture_resource(FILE *file, const char *directory, const char *name, const char *format, bool *first)
{
    return programs_write_resource(file, directory, name, name, format, first);
}

static void capture_objects(FILE *file, const Workload *work, size_t side)
{
    fputs("\"objects\":[", file);
    for (size_t object = 0; object < work->count; ++object)
    {
        char name[80];
        capture_object_name(name, work, side, object);
        fprintf(file, "%s{\"name\":\"%s\",\"resource\":\"%s\"}", object ? "," : "", work->input[object].name, name);
    }
    fputc(']', file);
}

static const char *capture_layout(const Workload *work, size_t layout)
{
    return work->layouts == 1 ? "fixed" : programs_layouts[layout];
}

static bool capture_case_plan(const Capture *capture, const Workload *work, char digest[65])
{
    char path[4096];
    FILE *file = capture_path(path, work->directory, "plan.json") ? fopen(path, "w") : NULL;
    bool valid = file != NULL;
    if (valid)
    {
        fprintf(file, "{\"version\":1,\"case\":\"%s\",\"unit\":\"relative-layout\",\"layouts\":[", programs_cases[work->index]);
        for (size_t layout = 0; layout < work->layouts; ++layout)
        {
            fprintf(file, "%s\"%s\"", layout ? "," : "", capture_layout(work, layout));
        }
        fprintf(file, "],\"sessions\":1,\"rounds\":%zu,\"rounds_per_block\":1,\"copies\":1,\"warmups\":1,"
            "\"metrics\":[{\"name\":\"wall_ms\",\"role\":\"primary\",\"budget_ppm\":%llu}]}\n",
            capture->rounds, (unsigned long long)capture->plan.runtime_ppm);
        valid = fclose(file) == 0 && capture_hash(path, digest);
    }
    return valid;
}

static bool capture_case_manifest(const Capture *capture, const Workload *work)
{
    char plan[65];
    char path[4096];
    FILE *file = capture_case_plan(capture, work, plan) && capture_path(path, work->directory, "manifest.bmf.json") ?
        fopen(path, "w") : NULL;
    bool valid = file != NULL;
    if (valid)
    {
        capture_record_header(file, capture, programs_cases[work->index], true);
        bool first = true;
        valid = programs_write_resource(file, work->directory, "observations", "observations.txt", "time-runs-v2", &first);
        valid = valid && capture_resource(file, work->directory, "commands.jsonl", "text", &first) &&
            capture_resource(file, work->directory, "inputs.tsv", "text", &first);
        for (size_t side = 0; valid && side < 3; ++side)
        {
            for (size_t object = 0; valid && object < work->count; ++object)
            {
                if (side == 2 || !work->input[object].common)
                {
                    char name[80];
                    char log[100];
                    capture_object_name(name, work, side, object);
                    snprintf(log, sizeof(log), "%s.compile", name);
                    valid = capture_resource(file, work->directory, name, "elf", &first) &&
                        capture_resource(file, work->directory, log, "text", &first);
                }
            }
            size_t limit = side == 2 ? 1 : work->layouts;
            for (size_t layout = 0; valid && layout < limit; ++layout)
            {
                char binary[80];
                capture_binary_name(binary, side, layout);
                const char *const suffixes[] = {"", ".link", ".output", ".stdout", ".stdout.stderr"};
                for (size_t i = 0; valid && i < sizeof(suffixes) / sizeof(*suffixes); ++i)
                {
                    char name[120];
                    snprintf(name, sizeof(name), "%s%s", binary, suffixes[i]);
                    valid = capture_resource(file, work->directory, name, i ? "text" : "elf", &first);
                }
            }
        }
        fprintf(file, "],\"extensions\":{\"paired\":{\"plan_sha256\":\"%s\",\"toolchain\":\"%s\",\"corpus\":\"%s\","
            "\"host\":\"%s\",\"recipe\":\"%s\",\"harness\":\"%s\"", plan, capture->toolchain, work->workload,
            capture->host, work->configuration, capture->harness);
        for (size_t role = 0; role < PAIRED_ROLES; ++role)
        {
            size_t side = role == 1 ? 1 : 0;
            fprintf(file, ",\"%s\":{\"source\":\"%s\",\"binaries\":[", paired_roles[role],
                side == 0 ? capture->base_revision : capture->candidate_revision);
            for (size_t layout = 0; layout < work->layouts; ++layout)
            {
                fprintf(file, "%s\"%s\"", layout ? "," : "", work->products[side].hashes[layout]);
            }
            fputs("]}", file);
        }
        const char *kernel = work->index == 5 ? "luaV_execute" : work->index == 6 ? "sqlite3_step" : "program_kernel";
        const char *override = capture->degrade && work->index == 4 ? "\"--helper-forms=atomic-access\"" : "null";
        fprintf(file, "},\"program_quality\":{\"version\":1,\"portfolio\":\"generated-programs-v1\",\"case\":\"%s\","
            "\"workload\":\"%s\",\"configuration\":\"%s\",\"synthetic_degradation\":%s,\"candidate_override\":%s,"
            "\"layout_symbols\":[\"main\",\"%s\"],\"oracle\":{\"compiler\":\"clang\",\"compiler_sha256\":\"%s\","
            "\"binary\":\"clang-binary-0\",\"output\":\"clang-binary-0.output\",\"exit_status\":0,",
            programs_cases[work->index], work->workload, work->configuration, capture->degrade ? "true" : "false",
            override, kernel, capture->compiler_hash[2]);
        capture_objects(file, work, 2);
        fputs("},\"roles\":{", file);
        for (size_t role = 0; role < PAIRED_ROLES; ++role)
        {
            size_t side = role == 1 ? 1 : 0;
            const Product *product = &work->products[side];
            fprintf(file, "%s\"%s\":{\"source\":\"%s\",\"compiler_sha256\":\"%s\",\"workload\":\"%s\","
                "\"configuration\":\"%s\",\"compile_wall_ns\":%llu,\"quality\":{",
                role ? "," : "", paired_roles[role], side == 0 ? capture->base_revision : capture->candidate_revision,
                capture->compiler_hash[side], work->workload, work->configuration, (unsigned long long)product->compile_ns);
            for (size_t i = 0; i < BUSTER_PROGRAM_METRICS; ++i)
            {
                fprintf(file, "%s\"%s\":", i ? "," : "", programs_metrics[i]);
                if (product->available[i])
                {
                    fprintf(file, "%llu", (unsigned long long)product->metrics[i]);
                }
                else
                {
                    fputs("null", file);
                }
            }
            fputs("},", file);
            capture_objects(file, work, side);
            fputs(",\"layouts\":[", file);
            for (size_t layout = 0; layout < work->layouts; ++layout)
            {
                char binary[80];
                capture_binary_name(binary, side, layout);
                fprintf(file, "%s{\"id\":\"%s\",\"order\":[", layout ? "," : "", capture_layout(work, layout));
                for (size_t i = 0; i < work->count; ++i)
                {
                    fprintf(file, "%s\"%s\"", i ? "," : "", work->input[work->order[layout][i]].name);
                }
                fprintf(file, "],\"binary\":\"%s\",\"output\":\"%s.output\",\"oracle_output\":\"clang-binary-0.output\","
                    "\"exit_status\":0,\"oracle_exit_status\":0}", binary, binary);
            }
            fputs("]}", file);
        }
        fputs("}}}}\n", file);
        valid = fclose(file) == 0 && valid;
    }
    return valid;
}

static CaptureStatus capture_case(const Capture *capture, Workload *work)
{
    work->reason = "missing or changed workload source or input";
    if (!capture_workload(capture, work))
    {
        return CAPTURE_INVALID;
    }
    char configuration[256];
    snprintf(configuration, sizeof(configuration), "%s\n%s\n%s\n%s\n%s\n",
        capture->recipe, capture->plan.digest, capture->harness, capture->toolchain, programs_cases[work->index]);
    if (!perf_sha256(perf_literal(configuration), work->configuration))
    {
        return CAPTURE_INVALID;
    }
    CaptureStatus status = CAPTURE_COMPLETE;
    for (size_t role = 0; status == CAPTURE_COMPLETE && role < 3; ++role)
    {
        size_t side = (role + 2) % 3;
        for (size_t i = 0; i < BUSTER_PROGRAM_METRICS; ++i)
        {
            work->products[side].available[i] = true;
        }
        for (size_t object = 0; status == CAPTURE_COMPLETE && object < work->count; ++object)
        {
            status = capture_compile(capture, work, side, object);
        }
        if (status != CAPTURE_COMPLETE)
        {
            work->reason = status == CAPTURE_UNSUPPORTED ? "incomplete Tier 1 function coverage; inspect retained compiler diagnostics" :
                status == CAPTURE_INCOMPLETE ? "capture deadline during object compilation" : "object build or report failed";
        }
    }
    for (size_t role = 0; status == CAPTURE_COMPLETE && role < 3; ++role)
    {
        size_t side = (role + 2) % 3;
        size_t layouts = side == 2 ? 1 : work->layouts;
        for (size_t layout = 0; status == CAPTURE_COMPLETE && layout < layouts; ++layout)
        {
            work->reason = "link failed or timed out";
            status = capture_link(capture, work, side, layout);
            if (status == CAPTURE_COMPLETE)
            {
                work->reason = "oracle mismatch, execution failure or deadline during semantic checks";
                status = capture_check(capture, work, side, layout);
            }
        }
    }
    if (status == CAPTURE_COMPLETE)
    {
        work->reason = "timing process failed or capture deadline expired during observations";
        status = capture_time(capture, work);
    }
    if (status == CAPTURE_COMPLETE)
    {
        work->reason = "sealing raw observations or retained objects failed";
        status = capture_case_manifest(capture, work) ? CAPTURE_COMPLETE : CAPTURE_INVALID;
    }
    if (status == CAPTURE_COMPLETE)
    {
        work->reason = "validated and timed every declared role and layout";
    }
    if (work->index == 6 && work->run_input[0] != 0)
    {
        unlink(work->run_input);
    }
    return status;
}

static void capture_digest_field(FILE *file, const char *name, const char *digest)
{
    fprintf(file, ",\"%s\":", name);
    if (digest[0])
    {
        programs_string(file, perf_literal(digest));
    }
    else
    {
        fputs("null", file);
    }
}

static bool capture_finish(const Capture *capture, const CaptureStatus *states, const char *const *reasons)
{
    char path[4096];
    FILE *file = capture_path(path, capture->output, "portfolio.json") ? fopen(path, "w") : NULL;
    bool valid = file != NULL;
    bool complete = true;
    if (valid)
    {
        uint64_t elapsed = (capture_now() - capture->started) / 1000000;
        fprintf(file, "{\"version\":1,\"portfolio\":\"generated-programs-v1\",\"profile\":\"%s\",\"plan_sha256\":\"%s\","
            "\"base\":\"%s\",\"candidate\":\"%s\",\"synthetic_degradation\":%s,\"budget_ms\":%llu,\"elapsed_ms\":%llu",
            capture->profile, capture->plan.digest, capture->base_revision, capture->candidate_revision,
            capture->degrade ? "true" : "false", (unsigned long long)capture->budget_ms, (unsigned long long)elapsed);
        capture_digest_field(file, "base_compiler_sha256", capture->compiler_hash[0]);
        capture_digest_field(file, "candidate_compiler_sha256", capture->compiler_hash[1]);
        fputs(",\"cases\":[", file);
        for (size_t i = 0; i < BUSTER_PROGRAM_CASES; ++i)
        {
            const char *name = programs_cases[i];
            fprintf(file, "%s{\"id\":\"%s\",\"status\":\"%s\",\"reason\":", i ? "," : "", name, capture_status_names[states[i]]);
            programs_string(file, perf_literal(reasons[i]));
            if (states[i] == CAPTURE_COMPLETE)
            {
                fprintf(file, ",\"plan\":\"%s-plan\",\"manifest\":\"%s-manifest\"", name, name);
            }
            fputc('}', file);
            complete = complete && (states[i] == CAPTURE_COMPLETE || states[i] == CAPTURE_NOT_SELECTED);
            printf("%s: %s (%s)\n", name, capture_status_names[states[i]], reasons[i]);
        }
        fputs("]}\n", file);
        valid = fclose(file) == 0;
    }
    file = valid && capture_path(path, capture->output, "manifest.tmp") ? fopen(path, "w") : NULL;
    valid = file != NULL;
    if (valid)
    {
        capture_record_header(file, capture, "generated-programs-v1", complete);
        bool first = true;
        valid = programs_write_resource(file, capture->output, "portfolio", "portfolio.json", "program-portfolio-v1", &first);
        char setup[4096];
        if (valid && capture_path(setup, capture->output, "toolchain.tsv") && access(setup, F_OK) == 0)
        {
            valid = capture_resource(file, capture->output, "toolchain.tsv", "text", &first);
        }
        for (size_t i = 0; valid && i < BUSTER_PROGRAM_CASES; ++i)
        {
            if (states[i] == CAPTURE_COMPLETE)
            {
                char id[80];
                char name[80];
                snprintf(id, sizeof(id), "%s-plan", programs_cases[i]);
                snprintf(name, sizeof(name), "%s/plan.json", programs_cases[i]);
                valid = programs_write_resource(file, capture->output, id, name, "json", &first);
                snprintf(id, sizeof(id), "%s-manifest", programs_cases[i]);
                snprintf(name, sizeof(name), "%s/manifest.bmf.json", programs_cases[i]);
                valid = valid && programs_write_resource(file, capture->output, id, name, "json", &first);
            }
        }
        fputs("]}\n", file);
        valid = fclose(file) == 0 && valid;
        char destination[4096];
        valid = valid && capture_path(destination, capture->output, "manifest.bmf.json") && rename(path, destination) == 0;
    }
    return valid;
}

static bool capture_clang_path(const Capture *capture, const char *flag, const char *name, char target[4096])
{
    Command command = {0};
    capture_add(&command, capture->clang);
    capture_add(&command, flag);
    PerfBuffer data = {0};
    bool valid = capture_run(capture, capture->output, &command, name, true, NULL) == 0 &&
        capture_bytes(capture->output, name, &data) && data.size > 1 && data.size < 4096 &&
        data.data[0] == '/' && data.data[data.size - 1] == '\n' && memchr(data.data, '\n', data.size - 1) == NULL;
    if (valid)
    {
        memcpy(target, data.data, data.size - 1);
        target[data.size - 1] = 0;
    }
    free(data.data);
    return valid;
}

// Clang and both Buster revisions resolve the same builtin-header tree.
// Hash the sorted relative names and contents without embedding a checkout path.
static bool capture_header_tree(FILE *file, const char *root, const char *relative)
{
    char directory[4096];
    struct dirent **entries = NULL;
    int count = capture_path(directory, root, relative) ? scandir(directory, &entries, NULL, alphasort) : -1;
    bool valid = count >= 0;
    for (int i = 0; i < count; ++i)
    {
        const char *name = entries[i]->d_name;
        if (valid && strcmp(name, ".") != 0 && strcmp(name, "..") != 0)
        {
            char next[4096];
            char path[4096];
            struct stat st;
            valid = capture_path(next, relative, name) && capture_path(path, root, next) && stat(path, &st) == 0;
            if (valid)
            {
                valid = S_ISDIR(st.st_mode) ? capture_header_tree(file, root, next) :
                    S_ISREG(st.st_mode) && capture_hash_line(file, path, next, NULL);
            }
        }
        free(entries[i]);
    }
    free(entries);
    return valid;
}

static bool capture_setup(Capture *capture)
{
    char path[4096];
    bool valid = capture_hash(capture->base, capture->compiler_hash[0]) &&
        capture_hash(capture->candidate, capture->compiler_hash[1]) &&
        capture_hash(capture->clang, capture->compiler_hash[2]) &&
        capture_hash("/proc/self/exe", capture->harness) &&
        capture_clang_path(capture, "-print-resource-dir", "clang-resource.txt", capture->resource_directory) &&
        setenv("BUSTER_CLANG_RESOURCE_DIR", capture->resource_directory, 1) == 0 &&
        unsetenv("CPATH") == 0 && unsetenv("C_INCLUDE_PATH") == 0;
    static const char *const tools[] = {"crt1.o", "crti.o", "crtn.o", "libc.so", "libm.so", "libc.so.6", "libm.so.6", "libdl.so.2"};
    FILE *file = valid && capture_path(path, capture->output, "toolchain.tsv") ? fopen(path, "w") : NULL;
    valid = file != NULL;
    if (valid)
    {
        fprintf(file, "compiler-build-recipe\t%s\nclang\t%s\nhost\t%s\nproducer\t%s\nresource-dir\t%s\n",
            capture->recipe, capture->compiler_hash[2], capture->host, capture->harness, capture->resource_directory);
        valid = capture_hash_line(file, "/usr/bin/ld.bfd", "ld.bfd", NULL) &&
            capture_header_tree(file, capture->resource_directory, "include");
        for (size_t i = 0; valid && i < sizeof(tools) / sizeof(*tools); ++i)
        {
            char flag[80];
            char name[80];
            char resource[4096];
            snprintf(flag, sizeof(flag), "-print-file-name=%s", tools[i]);
            snprintf(name, sizeof(name), "clang-file-%zu.txt", i);
            valid = capture_clang_path(capture, flag, name, resource) && capture_hash_line(file, resource, tools[i], NULL);
        }
        valid = fclose(file) == 0 && valid && capture_hash(path, capture->toolchain);
    }
    return valid;
}

static bool capture_identity_unchanged(const Capture *capture)
{
    char digest[65];
    const char *paths[] = {capture->base, capture->candidate, capture->clang};
    bool valid = true;
    for (size_t i = 0; valid && i < 3; ++i)
    {
        valid = capture_hash(paths[i], digest) && strcmp(digest, capture->compiler_hash[i]) == 0;
    }
    return valid;
}

static bool capture_fixture_check(void)
{
    const char complete[] = "tier1\tfunctions=1\tcompiled=1\tfallbacks=0\nhelpers\tunits=1\thelper=2\n";
    Workload work = {.count = 3};
    capture_order(&work);
    return capture_field(complete, "tier1\tfunctions=", "compiled") == 1 &&
        capture_field(complete, "tier1\tfunctions=", "fallbacks") == 0 &&
        capture_field(complete, "tier1\tfunctions=", "helper") == UINT64_MAX &&
        capture_field(complete, "helpers\tunits=", "helper") == 2 &&
        capture_field("helpers\tunits=1\thelper=2x\n", "helpers\tunits=", "helper") == UINT64_MAX &&
        work.order[0][1] == 1 && work.order[1][0] == 2 && work.order[2][1] == 2 && work.order[3][2] == 0;
}

static bool capture_options(Capture *capture, int argc, char **argv)
{
    struct {const char *name; const char **field;} options[] = {
        {"--base", &capture->base}, {"--candidate", &capture->candidate}, {"--clang", &capture->clang},
        {"--base-revision", &capture->base_revision}, {"--candidate-revision", &capture->candidate_revision},
        {"--plan", &capture->plan_path}, {"--profile", &capture->profile}, {"--output", &capture->output},
        {"--lua", &capture->lua}, {"--sqlite", &capture->sqlite}, {"--speedtest", &capture->speedtest},
        {"--scripts", &capture->scripts}, {"--recipe", &capture->recipe}, {"--host", &capture->host},
        {"--fixtures", &capture->fixtures}
    };
    bool valid = true;
    for (int i = 1; valid && i < argc; ++i)
    {
        const char *option = argv[i];
        if (strcmp(option, "--degrade-helper") == 0)
        {
            capture->degrade = true;
        }
        else if (strcmp(option, "--diagnostic") == 0)
        {
            capture->diagnostic = true;
        }
        else if (strcmp(option, "--budget-ms") == 0)
        {
            valid = ++i < argc && perf_uint64(perf_literal(argv[i]), &capture->budget_ms) && capture->budget_ms > 0;
        }
        else
        {
            bool found = false;
            for (size_t j = 0; j < sizeof(options) / sizeof(*options); ++j)
            {
                if (strcmp(option, options[j].name) == 0)
                {
                    found = ++i < argc && *options[j].field == NULL;
                    if (found)
                    {
                        *options[j].field = argv[i];
                    }
                    break;
                }
            }
            valid = found;
        }
    }
    return valid && capture->plan_path != NULL && capture->profile != NULL &&
        (strcmp(capture->profile, "targeted") == 0 || strcmp(capture->profile, "nightly") == 0) &&
        capture->base != NULL && capture->base[0] == '/' && capture->candidate != NULL && capture->candidate[0] == '/' &&
        capture->clang != NULL && capture->clang[0] == '/' && capture->output != NULL && capture->output[0] == '/' &&
        capture->fixtures != NULL && capture->fixtures[0] == '/' &&
        capture->base_revision != NULL && paired_hex(perf_literal(capture->base_revision), 40) &&
        capture->candidate_revision != NULL && paired_hex(perf_literal(capture->candidate_revision), 40) &&
        capture->recipe != NULL && paired_hex(perf_literal(capture->recipe), 64) &&
        capture->host != NULL && paired_hex(perf_literal(capture->host), 64);
}

int main(int argc, char **argv)
{
    int result = 2;
    if (argc == 2 && strcmp(argv[1], "--self-test") == 0)
    {
        bool valid = capture_fixture_check();
        printf("program-quality-capture: report parser and layout order %s\n", valid ? "checked" : "failed");
        result = valid ? 0 : 1;
    }
    else
    {
        Capture capture = {0};
        bool valid = capture_options(&capture, argc, argv) && programs_plan(capture.plan_path, &capture.plan);
        if (!valid)
        {
            fputs("usage: capture --plan PLAN --profile targeted|nightly --base /COMPILER --candidate /COMPILER "
                "--base-revision SHA --candidate-revision SHA --clang /CLANG --fixtures /DIR --recipe SHA256 "
                "--host SHA256 --output /NEW_DIR [--budget-ms N] [--diagnostic] [--degrade-helper] "
                "[--lua DIR --sqlite DIR --speedtest DIR --scripts DIR]\n", stderr);
        }
        uint32_t profile = valid ? perf_json_find(&capture.plan.json, perf_json_find(&capture.plan.json, 0, "profiles"), capture.profile) : UINT32_MAX;
        uint64_t ceiling = 0;
        uint64_t rounds = 0;
        valid = valid && programs_unsigned(&capture.plan.json, perf_json_find(&capture.plan.json, profile, "rounds"), &rounds) &&
            programs_unsigned(&capture.plan.json, perf_json_find(&capture.plan.json, profile, "budget_ms"), &ceiling) &&
            capture.budget_ms <= ceiling && mkdir(capture.output, 0700) == 0;
        if (valid)
        {
            capture.rounds = rounds;
            capture.budget_ms = capture.budget_ms ? capture.budget_ms : ceiling;
            capture.started = capture_now();
            capture.deadline = capture.started + capture.budget_ms * 1000000;
            bool prepared = capture_setup(&capture);
            size_t selected = strcmp(capture.profile, "targeted") == 0 ? 5 : BUSTER_PROGRAM_CASES;
            CaptureStatus states[BUSTER_PROGRAM_CASES];
            const char *reasons[BUSTER_PROGRAM_CASES];
            for (size_t i = 0; i < BUSTER_PROGRAM_CASES; ++i)
            {
                states[i] = i < selected ? CAPTURE_NOT_MEASURED : CAPTURE_NOT_SELECTED;
                reasons[i] = i < selected ? "capture preparation or time budget prevented this case" : "outside selected profile";
                if (i < selected && prepared && capture_now() < capture.deadline)
                {
                    Workload work = {.index = i, .layouts = i == 6 ? 1 : BUSTER_PROGRAM_LAYOUTS};
                    if (capture_path(work.directory, capture.output, programs_cases[i]) && mkdir(work.directory, 0700) == 0)
                    {
                        states[i] = capture_case(&capture, &work);
                        reasons[i] = work.reason;
                        prepared = capture_identity_unchanged(&capture);
                        if (!prepared)
                        {
                            states[i] = CAPTURE_INVALID;
                            reasons[i] = "compiler identity changed while capturing this case";
                        }
                    }
                    else
                    {
                        states[i] = CAPTURE_INVALID;
                        reasons[i] = "could not create the case evidence directory";
                    }
                }
            }
            result = capture_finish(&capture, states, reasons) ? 0 : 1;
        }
        perf_json_free(&capture.plan.json);
    }
    return result;
}
