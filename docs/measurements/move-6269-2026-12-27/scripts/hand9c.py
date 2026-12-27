# The build's two rules that know files by a part of their names. The build times found both: Develop compiled the tests at -O3 and two benchmark units that it leaves out
R='/home/user/wt-mod2/'
def edit(p,subs):
    t=open(R+p).read()
    for a,b in subs:
        c=t.count(a)
        if c!=1: raise SystemExit('%s: %d of %r'%(p,c,a[:160]))
        t=t.replace(a,b)
    open(R+p,'w').write(t)
edit('cmake/BusterSettings.cmake',[
('    lane_benchmark.c tools/dev/write_benchmark.c import_benchmark.c link_benchmark.c tools/dev/resolve_benchmark.c)','    lane_benchmark.c write_benchmark.c import_benchmark.c link_benchmark.c resolve_benchmark.c)'),
('''# source, and for a source that it doesn't name.
function(buster_compile_order output)''','''# source, and for a source that it doesn't name. Fails too for a unit to leave out that isn't a source: it would be built.
function(buster_compile_order output)'''),
('''        buster_settings_fail("the compile order doesn't name ${remaining}")
    endif()
''','''        buster_settings_fail("the compile order doesn't name ${remaining}")
    endif()
    foreach(name IN LISTS BUSTER_DEVELOP_ON_DEMAND BUSTER_SANITIZER_ON_DEMAND)
        if(NOT name IN_LIST names)
            buster_settings_fail("the units to leave out name ${name}, which isn't a source")
        endif()
    endforeach()
'''),
])
edit('src/buster/tools/codegen/presplit.c',[
('''// #681's pragma does for the checker's own: a file whose name has _test_, _test., _tests., test_ or fuzz in it.
''','''// #681's pragma does for the checker's own: a file in src/tests/, or whose name has _test_, _test., _tests., test_ or fuzz
// in it.
'''),
('''// Whether the file `name` (a path) is one of the tests': its base name has _test_, _test., _tests., test_ or fuzz in
// it, the rule of the record's measurements (#2559) and of the build guide's names for test files.
static bool presplit_test_file(const char* name, size_t length)
{
    size_t start = length;
    while (start > 0 && name[start - 1] != '/')
    {
        start -= 1;
    }
''','''// Whether the file `name` (a path) is one of the tests': it is in src/tests/ (the last src/ counts, since a checkout can
// be in a directory of any name), or its base name has _test_, _test., _tests., test_ or fuzz in it, the rule of the
// record's measurements (#2559).
static bool presplit_test_file(const char* name, size_t length)
{
    static const char source[] = "src/";
    static const char tests[] = "tests/";
    size_t start = length;
    while (start > 0 && name[start - 1] != '/')
    {
        start -= 1;
    }
    bool in_tests = false;
    for (size_t i = 0; i + sizeof(source) - 1 <= start; i += 1)
    {
        if ((i == 0 || name[i - 1] == '/') && memcmp(name + i, source, sizeof(source) - 1) == 0)
        {
            const size_t below = i + sizeof(source) - 1;
            in_tests = below + sizeof(tests) - 1 <= start && memcmp(name + below, tests, sizeof(tests) - 1) == 0;
        }
    }
'''),
('''    return presplit_contains(base, size, "_test_") ||''','''    return in_tests || presplit_contains(base, size, "_test_") ||'''),
])
edit('docs/commands/build.md',[
("""  as #681's pragma has the checker's: a function whose file's name has `_test_`,
  `_test.`, `_tests.`, `test_` or `fuzz` in it. No source changes, and no
  optimizer time on the tests; their commands run a few percent slower.
""","""  as #681's pragma has the checker's: a function whose file is in `src/tests/`,
  or has `_test_`, `_test.`, `_tests.`, `test_` or `fuzz` in its name. No source
  changes, and no optimizer time on the tests; their commands run a few percent
  slower.
""")])
edit('src/buster/tools/ci/build_regression.c',[
('''    pass("Develop builds in parts beside Release, which it leaves as it was, and its benchmark commands name Release");
''','''    pass("Develop builds in parts beside Release, which it leaves as it was, and its benchmark commands name Release");
    check_develop_tests();
'''),
('''// The Develop configuration (docs/commands/build.md, "Develop"; #2559): Release's flags with its main.c units split
''','''// The splitter knows the tests by where their files are, and Develop compiles their functions without the optimizer. In
// the executable unit each file in src/tests/ has to count as one and no other file: when the tests moved there (#6269)
// their names no longer said it, every one was optimized, and only the build's time showed it.
static void check_develop_tests(void)
{
    char splitter[PATH_MAX];
    char unit[PATH_MAX];
    char parts[PATH_MAX];
    snprintf(splitter, sizeof(splitter), "%s/codegen-tools/presplit", tree);
    snprintf(unit, sizeof(unit), "%s/CMakeFiles/buster_main_unit_executable.dir/Develop/src/buster/app/main_unit_executable.c.o", tree);
    snprintf(parts, sizeof(parts), "%s/develop-tests", work);
    if (mkdir(parts, 0755) != 0)
    {
        fail("can't create %s", parts);
    }
    char* report[] = { splitter, unit, "8", parts, "--tests-optnone", "--report", 0 };
    Text log = capture(report);
    uint32_t counts[2] = { 0 };
    for (char* line = strtok(log.data, "\\n"); line != 0; line = strtok(0, "\\n"))
    {
        if (strncmp(line, "presplit: file ", 15) == 0)
        {
            // Clang names a file from the directory that it shares with the build's, which is the root here.
            const bool expected = strncmp(line + 15, "src/tests/", 10) == 0;
            const bool marked = strstr(line, ", a test's") != 0;
            counts[expected] += 1;
            if (marked != expected)
            {
                fail("Develop's split takes a file for %s: %s", marked ? "a test's" : "the product's", line);
            }
        }
    }
    free(log.data);
    if (counts[0] == 0 || counts[1] == 0)
    {
        fail("Develop's split of the executable unit names %u files of the tests and %u others", counts[1], counts[0]);
    }
    pass("Develop compiles the functions of each file in src/tests/ without the optimizer, and no others");
}

// The Develop configuration (docs/commands/build.md, "Develop"; #2559): Release's flags with its main.c units split
'''),
])
