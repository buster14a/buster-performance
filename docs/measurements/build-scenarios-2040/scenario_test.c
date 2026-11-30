// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Original functional qualification for the build-scenario runner. This uses a tiny, disposable CMake/Ninja
// project and local cc, never the product build or Benchpress. Its timings are not performance evidence.
#define _GNU_SOURCE
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

typedef struct Bytes Bytes;
struct Bytes
{
    char* data;
    size_t size;
};

typedef struct Variable Variable;
struct Variable
{
    const char* name;
    const char* value;
};

typedef struct Test Test;
struct Test
{
    char directory[PATH_MAX];
    char repository[PATH_MAX];
    char harness[PATH_MAX];
    char path[16384];
    char home[PATH_MAX];
    char temporary[PATH_MAX];
    char clang[PATH_MAX];
    char ninja[PATH_MAX];
    char log[PATH_MAX];
    char revision[41];
    struct timespec worker_started;
    unsigned commands;
    unsigned checks;
    unsigned failures;
};

static void fatal(const char* operation)
{
    fprintf(stderr, "scenario-test: %s: %s\n", operation, strerror(errno));
    exit(2);
}

static void path(char output[PATH_MAX], const char* directory, const char* name)
{
    const size_t base = strlen(directory);
    const size_t tail = strlen(name);
    if (base + tail + 2 > PATH_MAX)
    {
        errno = ENAMETOOLONG;
        fatal("construct path");
    }
    memcpy(output, directory, base);
    output[base] = '/';
    memcpy(output + base + 1, name, tail + 1);
}

static void make_directory(const char* directory)
{
    if (mkdir(directory, 0700) != 0)
    {
        fatal(directory);
    }
}

static void write_bytes(const char* filename, const void* data, size_t size)
{
    FILE* file = fopen(filename, "wb");
    bool valid = file != NULL && fwrite(data, 1, size, file) == size;
    if (file != NULL)
    {
        valid = fclose(file) == 0 && valid;
    }
    if (!valid)
    {
        fatal(filename);
    }
}

static Bytes read_bytes(const char* filename)
{
    Bytes bytes = { 0 };
    FILE* file = fopen(filename, "rb");
    bool valid = file != NULL && fseek(file, 0, SEEK_END) == 0;
    const long length = valid ? ftell(file) : -1;
    valid = valid && length >= 0 && length < (1 << 24) && fseek(file, 0, SEEK_SET) == 0;
    if (valid)
    {
        bytes.size = (size_t)length;
        bytes.data = malloc(bytes.size + 1);
        valid = bytes.data != NULL && fread(bytes.data, 1, bytes.size, file) == bytes.size;
    }
    if (file != NULL)
    {
        valid = fclose(file) == 0 && valid;
    }
    if (!valid)
    {
        fatal(filename);
    }
    bytes.data[bytes.size] = 0;
    return bytes;
}

static bool contains(const char* filename, const char* expected)
{
    const Bytes text = read_bytes(filename);
    const bool found = strstr(text.data, expected) != NULL;
    free(text.data);
    return found;
}

static void expect(Test* test, bool passed, const char* label)
{
    test->checks += 1;
    test->failures += !passed;
    printf("scenario-test: %s: %s\n", passed ? "PASS" : "FAIL", label);
    if (!passed)
    {
        fprintf(stderr, "scenario-test: latest command log: %s\n", test->log);
    }
    fflush(stdout);
}

static int execute(Test* test, const char* directory, char* const arguments[], const Variable* variables)
{
    char name[64];
    snprintf(name, sizeof(name), "command-%u.log", ++test->commands);
    path(test->log, test->directory, name);
    fflush(stdout);
    const pid_t child = fork();
    if (child == 0)
    {
        bool ready = clearenv() == 0 && setenv("PATH", test->path, 1) == 0 && setenv("HOME", test->home, 1) == 0 &&
                     setenv("TMPDIR", test->temporary, 1) == 0 && setenv("LC_ALL", "C", 1) == 0 && setenv("TZ", "UTC", 1) == 0 &&
                     setenv("SOURCE_DATE_EPOCH", "1792454400", 1) == 0 && chdir(directory) == 0;
        for (const Variable* variable = variables; ready && variable != NULL && variable->name != NULL; variable += 1)
        {
            ready = setenv(variable->name, variable->value, 1) == 0;
        }
        const int log = open(test->log, O_WRONLY | O_CREAT | O_TRUNC, 0600);
        ready = ready && log >= 0 && dup2(log, STDOUT_FILENO) >= 0 && dup2(log, STDERR_FILENO) >= 0;
        if (log >= 0)
        {
            close(log);
        }
        alarm(90);
        if (ready)
        {
            execvp(arguments[0], arguments);
        }
        _exit(127);
    }
    int status = 0;
    pid_t waited = -1;
    do
    {
        waited = child > 0 ? waitpid(child, &status, 0) : -1;
    }
    while (waited < 0 && errno == EINTR);
    return waited == child && child > 0 && WIFEXITED(status) ? WEXITSTATUS(status) : 125;
}

static void command(Test* test, char* const arguments[])
{
    if (execute(test, test->repository, arguments, NULL) != 0)
    {
        const Bytes log = read_bytes(test->log);
        fputs(log.data, stderr);
        free(log.data);
        errno = ECHILD;
        fatal(arguments[0]);
    }
}

static void program(char output[PATH_MAX], const char* name)
{
    const char* environment = getenv("PATH");
    char* paths = strdup(environment != NULL ? environment : "/usr/bin:/bin");
    char* cursor = paths;
    bool found = false;
    for (char* directory = paths != NULL ? strsep(&cursor, ":") : NULL; directory != NULL && !found;
         directory = strsep(&cursor, ":"))
    {
        char candidate[PATH_MAX];
        path(candidate, directory[0] != 0 ? directory : ".", name);
        found = access(candidate, X_OK) == 0 && realpath(candidate, output) != NULL;
    }
    free(paths);
    if (!found)
    {
        errno = ENOENT;
        fatal(name);
    }
}

static void fixture(Test* test)
{
    static const char cmake[] =
        "cmake_minimum_required(VERSION 3.25)\n"
        "project(BuildScenarioFixture C)\n"
        "set(CMAKE_C_FLAGS_RELEASE \"-O0\")\n"
        "add_executable(fixture_link src/buster/compiler/main.c src/buster/compiler/tier1_model_measure.c\n"
        "  src/buster/compiler/c_checker_driver_test.c src/buster/compiler/c_checker_test.c)\n"
        "set_target_properties(fixture_link PROPERTIES OUTPUT_NAME compiler.link)\n"
        "target_compile_options(fixture_link PRIVATE -ffunction-sections -fdata-sections -fno-ident)\n"
        "set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS cmake/BusterStartOrder.txt)\n"
        "file(STRINGS \"${CMAKE_CURRENT_SOURCE_DIR}/cmake/BusterStartOrder.txt\" order)\n"
        "set(sections \"SECTIONS {\\n .text.buster_order : {\\n\")\n"
        "foreach(line IN LISTS order)\n"
        "  string(REGEX REPLACE \"^[^ ]+ +\" \"\" symbol \"${line}\")\n"
        "  string(APPEND sections \"  CMakeFiles/fixture_link.dir/Release/src/buster/compiler/main.c.o(.text.${symbol} .text.${symbol}.*)\\n\")\n"
        "endforeach()\n"
        "string(APPEND sections \" }\\n}\\nINSERT BEFORE .text;\\n\")\n"
        "configure_file(cmake/start-order.ld.in start-order.ld @ONLY)\n"
        "target_link_options(fixture_link PRIVATE \"-Wl,-T,${CMAKE_BINARY_DIR}/start-order.ld\")\n"
        "set_property(TARGET fixture_link APPEND PROPERTY LINK_DEPENDS \"${CMAKE_BINARY_DIR}/start-order.ld\")\n"
        "set(binary \"${CMAKE_BINARY_DIR}/$<CONFIG>/compiler\")\n"
        "add_custom_command(OUTPUT \"${binary}\"\n"
        "  COMMAND ${CMAKE_COMMAND} -DBAKE=${BUSTER_BAKE} -DINPUT=$<TARGET_FILE:fixture_link> -DOUTPUT=${binary}\n"
        "    -DSOURCE=${CMAKE_CURRENT_SOURCE_DIR} -P ${CMAKE_CURRENT_SOURCE_DIR}/cmake/BusterPostLink.cmake\n"
        "  DEPENDS fixture_link cmake/BusterPostLink.cmake VERBATIM)\n"
        "add_custom_target(compiler DEPENDS \"${binary}\")\n";
    static const char postlink[] =
        "file(READ \"${SOURCE}/fixture-mode.txt\" mode)\n"
        "file(READ \"${SOURCE}/src/buster/compiler/tier1_model_measure.c\" leaf)\n"
        "if(mode STREQUAL \"fail\\n\" AND leaf MATCHES \"buster-build-scenarios\")\n"
        "  message(FATAL_ERROR \"deliberate build-scenario fixture failure\")\n"
        "endif()\n"
        "if(mode STREQUAL \"stale\\n\" AND EXISTS \"${OUTPUT}\")\n"
        "  return()\n"
        "endif()\n"
        "file(COPY_FILE \"${INPUT}\" \"${OUTPUT}\")\n"
        "if(BAKE)\n"
        "  file(APPEND \"${OUTPUT}\" \"buster synthetic baked tables\\n\")\n"
        "endif()\n";
    static const char main_source[] =
        "#include \"host_isa.h\"\n"
        "__attribute__((noinline)) int tokenize_with_flags(void) { return 7; }\n"
        "__attribute__((noinline)) int main_information(void) { return 13; }\n"
        "int main(void) { return tokenize_with_flags() + main_information() == 20 ? 0 : 1; }\n";
    static const struct
    {
        const char* path;
        const char* text;
    } files[] = {
        { "CMakeLists.txt", cmake },
        { "cmake/BusterPostLink.cmake", postlink },
        { "cmake/BusterStartOrder.txt", "main.c tokenize_with_flags\nmain.c main_information\n" },
        { "cmake/start-order.ld.in", "@sections@" },
        { "src/buster/compiler/main.c", main_source },
        { "src/buster/compiler/host_isa.h", "#ifndef FIXTURE_HOST_ISA_H\n#define FIXTURE_HOST_ISA_H\n#endif\n" },
        { "src/buster/compiler/tier1_model_measure.c", "#include \"host_alias.h\"\nint leaf(void) { return 1; }\n" },
        { "src/buster/compiler/c_checker_driver_test.c", "int checker_private(void) { return 2; }\n" },
        { "src/buster/compiler/c_checker_test.c", "int checker_shared(void) { return 3; }\n" },
        { "fixture-mode.txt", "normal\n" },
        { "notes with spaces.txt", "Original synthetic qualification input.\n" },
    };
    static const char* const directories[] = { "cmake", "src", "src/buster", "src/buster/compiler" };
    for (size_t i = 0; i < sizeof(directories) / sizeof(directories[0]); i += 1)
    {
        char directory[PATH_MAX];
        path(directory, test->repository, directories[i]);
        make_directory(directory);
    }
    for (size_t i = 0; i < sizeof(files) / sizeof(files[0]); i += 1)
    {
        char filename[PATH_MAX];
        path(filename, test->repository, files[i].path);
        write_bytes(filename, files[i].text, strlen(files[i].text));
    }
    char alias[PATH_MAX];
    path(alias, test->repository, "src/buster/compiler/host_alias.h");
    if (symlink("host_isa.h", alias) != 0)
    {
        fatal("create tracked source symlink");
    }
    char* init[] = { "git", "init", "-q", "--template=", NULL };
    command(test, init);
}

static void snapshot_harness(Test* test)
{
    char source[PATH_MAX];
    char directory[PATH_MAX];
    memcpy(source, test->harness, strlen(test->harness) + 1);
    char* slash = strrchr(source, '/');
    if (slash == source)
    {
        slash[1] = 0;
    }
    else
    {
        *slash = 0;
    }
    path(directory, test->directory, "harness");
    make_directory(directory);
    static const char* const files[] = { "run.sh", "observe.c" };
    for (size_t i = 0; i < sizeof(files) / sizeof(files[0]); i += 1)
    {
        char original[PATH_MAX];
        char copied[PATH_MAX];
        path(original, source, files[i]);
        path(copied, directory, files[i]);
        const Bytes bytes = read_bytes(original);
        write_bytes(copied, bytes.data, bytes.size);
        free(bytes.data);
    }
    // Bash can read more of a running script after a long child command. Every case uses one snapshot,
    // including its compiled observer, even if a developer edits the original harness during qualification.
    path(test->harness, directory, "run.sh");
}

static void commit(Test* test, const char* mode)
{
    char filename[PATH_MAX];
    path(filename, test->repository, "fixture-mode.txt");
    write_bytes(filename, mode, strlen(mode));
    char* add[] = { "git", "add", "--all", NULL };
    char* commit[] = { "git", "-c", "user.name=Scenario fixture", "-c", "user.email=scenario-fixture@example.invalid",
                       "commit", "-qm", "Original synthetic scenario fixture", NULL };
    char* revision[] = { "git", "rev-parse", "HEAD", NULL };
    command(test, add);
    command(test, commit);
    command(test, revision);
    const Bytes sha = read_bytes(test->log);
    if (sha.size != 41 || sha.data[40] != '\n')
    {
        errno = EINVAL;
        fatal("read fixture revision");
    }
    memcpy(test->revision, sha.data, 40);
    test->revision[40] = 0;
    free(sha.data);
}

static int verify(Test* test, const char* prepared)
{
    char* arguments[] = { "bash", test->harness, "verify", (char*)prepared, NULL };
    return execute(test, test->repository, arguments, NULL);
}

static void prepare(Test* test, const char* name, const char* scenario, char output[PATH_MAX])
{
    path(output, test->directory, name);
    char* arguments[] = { "bash", test->harness, "prepare", "nightly", (char*)scenario, output,
                          test->revision, test->revision, NULL };
    command(test, arguments);
}

static void changed_file(Test* test, const char* prepared, const char* relative, const char* label)
{
    char filename[PATH_MAX];
    path(filename, prepared, relative);
    const Bytes original = read_bytes(filename);
    FILE* file = fopen(filename, "ab");
    if (file == NULL || fputs("altered prepared input\n", file) < 0 || fclose(file) != 0)
    {
        fatal(filename);
    }
    expect(test, verify(test, prepared) != 0, label);
    write_bytes(filename, original.data, original.size);
    free(original.data);
}

static void integrity(Test* test)
{
    char prepared[PATH_MAX];
    char filename[PATH_MAX];
    prepare(test, "integrity", "leaf", prepared);
    expect(test, verify(test, prepared) == 0, "fresh preparation includes source symlinks and spaced names");
    path(filename, prepared, "base/_build");
    make_directory(filename);
    expect(test, verify(test, prepared) != 0, "a stale build directory is rejected");
    if (rmdir(filename) != 0)
    {
        fatal(filename);
    }
    path(filename, prepared, "base/unlisted.c");
    write_bytes(filename, "int unlisted;\n", 14);
    expect(test, verify(test, prepared) != 0, "an unlisted source file is rejected");
    if (unlink(filename) != 0)
    {
        fatal(filename);
    }
    path(filename, prepared, "base/unlisted-link");
    if (symlink("src/buster/compiler/main.c", filename) != 0)
    {
        fatal(filename);
    }
    expect(test, verify(test, prepared) != 0, "an unlisted symlink is rejected");
    if (unlink(filename) != 0)
    {
        fatal(filename);
    }
    path(filename, prepared, "base/src/buster/compiler/host_alias.h");
    if (unlink(filename) != 0 || symlink("main.c", filename) != 0)
    {
        fatal(filename);
    }
    expect(test, verify(test, prepared) != 0, "a changed tracked symlink target is rejected");
    if (unlink(filename) != 0 || symlink("host_isa.h", filename) != 0)
    {
        fatal(filename);
    }
    path(filename, prepared, "base/src/buster/compiler/main.c");
    struct stat mode = { 0 };
    if (stat(filename, &mode) != 0 || chmod(filename, mode.st_mode ^ S_IXUSR) != 0)
    {
        fatal(filename);
    }
    expect(test, verify(test, prepared) != 0, "a changed tracked file mode is rejected");
    if (chmod(filename, mode.st_mode) != 0)
    {
        fatal(filename);
    }
    changed_file(test, prepared, "base/src/buster/compiler/main.c", "changed source bytes are rejected");
    changed_file(test, prepared, "base.sha256", "an altered source manifest is rejected");
    changed_file(test, prepared, "observe", "an altered observer binary is rejected");
    changed_file(test, prepared, "scenario.tsv", "altered scenario metadata is rejected");
    changed_file(test, prepared, "base.tsv", "altered source identities are rejected");
    expect(test, verify(test, prepared) == 0, "all integrity probes restore a valid prepared bundle");
}

static int worker(Test* test, const char* prepared, const char* output, const char* scenario)
{
    make_directory(output);
    char observer[PATH_MAX];
    char usage[PATH_MAX];
    path(observer, prepared, "observe");
    path(usage, output, "locked-block.usage.tsv");
    const Variable variables[] = {
        { "work", prepared },
        { "out", output },
        { "jobs", "1" },
        { "scenario", scenario },
        { "order", "candidate-first" },
        { "cache", "disabled" },
        { "clang", test->clang },
        { "ninja", test->ninja },
        { "arch", "native" },
        { NULL, NULL },
    };
    if (clock_gettime(CLOCK_MONOTONIC, &test->worker_started) != 0)
    {
        fatal("read synthetic worker start");
    }
    char* arguments[] = { observer, "run", usage, "--", "bash", test->harness, "_worker", NULL };
    return execute(test, test->repository, arguments, variables);
}

static void occupation(Test* test, const char* output)
{
    struct timespec now;
    if (clock_gettime(CLOCK_MONOTONIC, &now) != 0)
    {
        fatal("read synthetic worker end");
    }
    const double seconds = (double)(now.tv_sec - test->worker_started.tv_sec) +
                           (double)(now.tv_nsec - test->worker_started.tv_nsec) / 1e9;
    char text[512];
    char filename[PATH_MAX];
    const int length = snprintf(text, sizeof(text), "wall_s\t%.9f\nbudget_s\t120\n"
                                "scope\tharness entry through first final evidence seal\n"
                                "excludes\tfinal manifest refresh, lock wait and caller cleanup\n", seconds);
    if (length < 0 || (size_t)length >= sizeof(text))
    {
        fatal("format synthetic occupation");
    }
    path(filename, output, "lock-occupation.tsv");
    write_bytes(filename, text, (size_t)length);
}

static void seal_fixture(Test* test, const char* prepared, const char* output)
{
    char filename[PATH_MAX];
    path(filename, prepared, "scenario.tsv");
    const Bytes scenario = read_bytes(filename);
    path(filename, output, "scenario.tsv");
    write_bytes(filename, scenario.data, scenario.size);
    free(scenario.data);
    static const char block[] = "cpus\t0\njobs\t1\nbudget_s\t120\norder\tcandidate-first\ncache\tdisabled\n"
                                "configuration\tRelease\narchitecture\tznver5\nlinker\tlld\n";
    path(filename, output, "block.tsv");
    write_bytes(filename, block, sizeof(block) - 1);
    static const char note[] = "SYNTHETIC EXAMPLE: original tiny CMake/Ninja graph, executed by local cc.\n"
                               "No Benchpress access or exclusive host lock. No production performance evidence.\n"
                               "CPU, architecture and linker metadata exercise the schema; they do not describe this host.\n";
    static const char* const receipts[] = { "harness.txt", "toolchain.txt", "host-before.txt", "host-after.txt", "lock-owner.txt" };
    for (size_t i = 0; i < sizeof(receipts) / sizeof(receipts[0]); i += 1)
    {
        path(filename, output, receipts[i]);
        write_bytes(filename, note, sizeof(note) - 1);
    }
    const Variable variables[] = {
        { "work", prepared },
        { "out", output },
        { "profile_name", "nightly" },
        { "scenario", "leaf" },
        { "cpus", "0" },
        { "jobs", "1" },
        { "budget", "120" },
        { "order", "candidate-first" },
        { "cache", "disabled" },
        { NULL, NULL },
    };
    char* arguments[] = { "bash", test->harness, "_fixture-seal", "complete", "inconclusive", NULL };
    occupation(test, output);
    int status = execute(test, test->repository, arguments, variables);
    if (status == 0)
    {
        // As in the producer, record through the first evidence seal and then refresh the resource hashes.
        occupation(test, output);
        status = execute(test, test->repository, arguments, variables);
    }
    expect(test, status == 0, "the common producer seals complete synthetic side receipts");
    path(filename, output, "manifest.bmf.json");
    expect(test, access(filename, R_OK) == 0 && contains(filename, "\"kind\": \"synthetic_example\""),
           "functional qualification cannot be labeled measured evidence");
}

static void scenarios(Test* test)
{
    static const char* const names[] = { "clean-unity", "no-op", "leaf", "shared-header", "checker-private",
                                        "checker-shared", "generated-input", "build-option", "link-input" };
    for (size_t i = 0; i < sizeof(names) / sizeof(names[0]); i += 1)
    {
        char prepared[PATH_MAX];
        char output[PATH_MAX];
        char record[PATH_MAX];
        char name[96];
        prepare(test, names[i], names[i], prepared);
        snprintf(name, sizeof(name), "%s-result", names[i]);
        path(output, test->directory, name);
        const int status = worker(test, prepared, output, names[i]);
        snprintf(name, sizeof(name), "%s: real paired graph, clean reference and restoration", names[i]);
        expect(test, status == 0, name);
        if (status == 0)
        {
            path(record, output, "base/complete");
            const bool base = access(record, F_OK) == 0;
            path(record, output, "candidate/complete");
            expect(test, base && access(record, F_OK) == 0, "both sides have complete receipts");
            if (strcmp(names[i], "leaf") == 0)
            {
                seal_fixture(test, prepared, output);
            }
            if (strcmp(names[i], "generated-input") == 0)
            {
                path(record, output, "candidate/measured.work.tsv");
                expect(test, contains(record, "compiles\t0\n") && contains(record, "compile_and_links\t0\n") &&
                             contains(record, "compiler_invocations\t1\n") && contains(record, "links\t1\n") &&
                             contains(record, "bakes\t1\n"), "generated input changes the real link without compilation");
            }
        }
    }
}

static void failure(Test* test, const char* name, const char* label, const char* mode, const char* diagnostic)
{
    commit(test, mode);
    char prepared[PATH_MAX];
    char output[PATH_MAX];
    char source[PATH_MAX];
    char record[PATH_MAX];
    char output_name[80];
    prepare(test, name, "leaf", prepared);
    path(source, prepared, "candidate/src/buster/compiler/tier1_model_measure.c");
    const Bytes original = read_bytes(source);
    snprintf(output_name, sizeof(output_name), "%s-result", name);
    path(output, test->directory, output_name);
    const int status = worker(test, prepared, output, "leaf");
    expect(test, status != 0, label);
    path(record, output, "candidate/complete");
    expect(test, access(record, F_OK) != 0, "failed side cannot publish completion");
    const Bytes restored = read_bytes(source);
    expect(test, original.size == restored.size && memcmp(original.data, restored.data, original.size) == 0,
           "failed side restores every edited source byte");
    free(restored.data);
    free(original.data);
    if (diagnostic != NULL)
    {
        path(record, output, "candidate/measured.log");
        expect(test, access(record, R_OK) == 0 && contains(record, diagnostic), "failure reached the deliberately broken build edge");
    }
    else
    {
        expect(test, contains(test->log, "dependency or output check"), "stale executable fails output validation");
    }
    path(record, prepared, "candidate/_build/Release/compiler");
    expect(test, access(record, F_OK) != 0, "failed side invalidates its executable");
    path(record, output, "candidate/aborted.tsv");
    expect(test, access(record, R_OK) == 0 && contains(record, "source_restoration\tpassed\nproduct\tinvalidated\n"),
           "failed side records restoration and invalidation");
}

int main(int argc, char** argv)
{
    Test test = { 0 };
    if (argc != 2 || realpath(argv[1], test.harness) == NULL)
    {
        fputs("usage: scenario-test /absolute/path/to/run.sh\n", stderr);
        exit(2);
    }
    char cc[PATH_MAX];
    char bin[PATH_MAX];
    char cmake[PATH_MAX];
    program(cc, "cc");
    program(cmake, "cmake");
    program(test.ninja, "ninja");
    const char* temporary = getenv("TMPDIR");
    path(test.directory, temporary != NULL && temporary[0] != 0 ? temporary : "/tmp", "buster-scenarios-test-XXXXXX");
    if (mkdtemp(test.directory) == NULL)
    {
        fatal("create qualification directory");
    }
    path(test.repository, test.directory, "repository");
    path(test.home, test.directory, "home");
    path(test.temporary, test.directory, "tmp");
    path(bin, test.directory, "bin");
    make_directory(test.repository);
    make_directory(test.home);
    make_directory(test.temporary);
    make_directory(bin);
    path(test.clang, bin, "clang");
    if (symlink(cc, test.clang) != 0)
    {
        fatal("create local compiler identity");
    }
    const char* inherited = getenv("PATH");
    const int length = snprintf(test.path, sizeof(test.path), "%s:%s", bin, inherited != NULL ? inherited : "/usr/bin:/bin");
    if (length < 0 || (size_t)length >= sizeof(test.path))
    {
        fatal("construct qualification PATH");
    }
    snapshot_harness(&test);
    fixture(&test);
    commit(&test, "normal\n");
    integrity(&test);
    scenarios(&test);
    failure(&test, "stale-output", "a stale executable is rejected", "stale\n", NULL);
    failure(&test, "failed-build", "a failing build restores its input", "fail\n", "deliberate build-scenario fixture failure");
    printf("Build scenario functional qualification: %u checks, %u failures (synthetic graph; no performance claim)\n",
           test.checks, test.failures);
    const char* keep = getenv("BUSTER_SCENARIO_TEST_KEEP");
    if (test.failures == 0 && (keep == NULL || strcmp(keep, "1") != 0))
    {
        char* remove[] = { "rm", "-rf", "--", test.directory, NULL };
        if (execute(&test, "/", remove, NULL) != 0)
        {
            test.failures += 1;
        }
    }
    else
    {
        fprintf(stderr, "scenario-test: retained qualification files: %s\n", test.directory);
    }
    return test.failures != 0;
}
