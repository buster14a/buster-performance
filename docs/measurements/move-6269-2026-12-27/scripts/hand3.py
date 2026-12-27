# Hand edits, part 3: build_regression, the codegen fixture, session-toolchain, changes.c
R='/home/user/wt-mod2/'
def edit(p,subs):
    t=open(R+p).read()
    for s in subs:
        a,b=s[0],s[1]; n=s[2] if len(s)>2 else 1
        c=t.count(a)
        if c!=n: raise SystemExit('%s: expected %d, found %d: %r'%(p,n,c,a[:160]))
        t=t.replace(a,b)
    open(R+p,'w').write(t)
edit('src/samples/tools/codegen/CMakeLists.txt',[('BUSTER_CODEGEN_MODULE_DIR ../../../cmake ABSOLUTE','BUSTER_CODEGEN_MODULE_DIR ../../../../cmake ABSOLUTE')])
edit('src/buster/tools/ci/session-toolchain.c',[('format_text(root_candidate, sizeof(root_candidate), "%s/../..", executable);','format_text(root_candidate, sizeof(root_candidate), "%s/../../../..", executable);')])
edit('src/buster/tools/ci/build_regression.c',[
 ('''// (CMakeFiles/buster_NAME.dir/CONFIG/src/buster/compiler/NAME.c.o), into `object`.
''','''// (CMakeFiles/buster_NAME.dir/CONFIG/src/buster/app/NAME.c.o), into `object`.
'''),
 ('"CMakeFiles/buster_%.*s.dir/%s/src/buster/compiler/%s.o"','"CMakeFiles/buster_%.*s.dir/%s/src/buster/app/%s.o"'),
 ('static const char compiler_prefix[] = "src/buster/compiler/";','static const char unit_prefix[] = "src/buster/app/";'),
 ('''                const bool compiler = strncmp(repo_path, compiler_prefix, sizeof(compiler_prefix) - 1) == 0;
                const char* path = compiler ? repo_path + sizeof(compiler_prefix) - 1 : repo_path;
                self = self || (compiler && strcmp(path, unit_name) == 0);
''','''                const bool below = strncmp(repo_path, unit_prefix, sizeof(unit_prefix) - 1) == 0;
                const char* path = below ? repo_path + sizeof(unit_prefix) - 1 : repo_path;
                self = self || (below && strcmp(path, unit_name) == 0);
'''),
 ('if (strncmp(file->path, "tests/", 6) == 0)','if (strncmp(file->path, "src/samples/", 12) == 0)'),
 ('''                                         "    /fixture/src/buster/compiler/%s\\n",
                                         outputs[unit]''','''                                         "    /fixture/src/buster/app/%s\\n",
                                         outputs[unit]'''),
 ('/Develop/src/buster/compiler/main_unit_unknown.c.o:','/Develop/src/buster/app/main_unit_unknown.c.o:'),
 ('/Develop/src/buster/compiler/other_benchmark.c.o:','/Develop/src/buster/tools/dev/other_benchmark.c.o:'),
 ('"tools/dev/write_benchmark.c link_benchmark.c main_unit_dynamic.c main_unit_executable.c "','"link_benchmark.c main_unit_dynamic.c main_unit_executable.c write_benchmark.c "'),
 ('''mkdir("cmake", 0755) != 0 || mkdir("tools", 0755) != 0 ||
        mkdir("src/buster/tools/codegen", 0755) != 0)''','''mkdir("cmake", 0755) != 0 || mkdir("src", 0755) != 0 ||
        mkdir("src/buster", 0755) != 0 || mkdir("src/buster/tools", 0755) != 0 || mkdir("src/buster/tools/codegen", 0755) != 0)'''),
])
edit('src/buster/tools/ci/changes.c',[
 ('"\\\\.github/.*|src/buster/tools/ci/.*|src/tests/tools/ci/.*|src/buster/tools/dev/performance/paired\\\\.c|build\\\\.sh|CMakeLists\\\\.txt|CMakePresets\\\\.json|cmake/.*|src/buster/compiler/(profile\\\\.c|profile_order\\\\.h|import_benchmark\\\\.c)|tools/wavefront/wf_driver_flags\\\\.h"',
  '"\\\\.github/.*|src/buster/tools/ci/.*|src/tests/tools/ci/.*|src/samples/tools/.*|src/buster/tools/dev/performance/paired\\\\.c|build\\\\.sh|CMakeLists\\\\.txt|CMakePresets\\\\.json|cmake/.*|src/buster/tools/dev/(profile\\\\.c|profile_order\\\\.h|import_benchmark\\\\.c|driver_flags\\\\.h)"'),
 ('''    // A translation unit of its own (the build's *_benchmark.c, cmake/BusterSettings.cmake), whose includes it
    // measures; or, for one in main.c's units, `sources`.
''','''    // A translation unit of its own in src/buster/tools/dev/ (the build's *_benchmark.c, cmake/BusterSettings.cmake),
    // whose includes it measures; or, for the compiler, `sources`.
'''),
 ('.unit = "tools/dev/write_benchmark.c"','.unit = "write_benchmark.c"'),
 ('.unit = "tools/dev/resolve_benchmark.c"','.unit = "resolve_benchmark.c"'),
 ('.paths = "src/buster/compiler/(foreign[a-z0-9_]*|runtime|inflate|zstd_decompress)\\\\.c"','.paths = "src/buster/linker/[a-z0-9_]*\\\\.c"'),
 ('''        .sources = "c_wavefront[a-z0-9_]*",
        .paths = "src/buster/compiler/c_wavefront[a-z0-9_]*\\\\.(c|h)|tools/wavefront/.*\\\\.(c|h)|tools/wavefront/(wf_cc_glibc\\\\.allow|drivers\\\\.flags)",
''','''        .sources = "[a-z0-9_]*",
        // C's engine and optimizer without the C++ front end, its drivers, its tests and its tools.
        .paths = "src/buster/compiler/([a-z0-9_]*|opt/.*)\\\\.(c|h)|src/buster/os\\\\.h|src/buster/app/(cc|cc_start|opt|cxx)\\\\.c|src/buster/app/(cc_glibc\\\\.allow|drivers\\\\.flags)|src/tests/compiler/.*\\\\.(c|h)|src/buster/tools/dev/(bench|driver_flags|hot_functions|memtrace|opt_bench|pad|revisions|t3_trips)[a-z_]*\\\\.(c|h)",
'''),
 ('changes_includes(root, text_concat(text_c("src/buster/compiler/"), text_c(changes_benchmarks[benchmark].unit)))','changes_includes(root, text_concat(text_c(BUSTER_CHANGES_UNITS), text_c(changes_benchmarks[benchmark].unit)))'),
 ('changes_files_match("src/buster/compiler/", "(link|floors)_benchmark\\\\.c|floors_input\\\\.c|runtime_paths\\\\.h", "", files)','changes_files_match("src/buster/", "tools/dev/((link|floors)_benchmark|floors_input)\\\\.c|linker/runtime_paths\\\\.h", "", files)'),
 ('changes_files_match("src/buster/compiler/", "foreign_benchmark", "\\\\.c", files)','changes_files_match(BUSTER_CHANGES_UNITS, "resolve_benchmark", "\\\\.c", files)'),
 ('''        // #2053: runtime fixtures and their catalogs are under tests/, never Markdown, which counts as documentation.
        .name = "runtime fixtures and catalogs under tests/ are code",
        .files = "src/samples/linker/catalog.tsv src/samples/linker/0001.c tests/arena/0001.c",
''','''        // #2053: samples and their catalogs are never Markdown, which counts as documentation.
        .name = "samples and their catalogs are code",
        .files = "src/samples/linker/catalog.tsv src/samples/linker/0001.c src/samples/tools/0001.c",
'''),
 ('.name = "a Markdown file under tests/ is documentation, so no fixture or catalog is one"','.name = "a Markdown file among the samples is documentation, so no sample or catalog is one"'),
 ('{ "src/buster/compiler/foreign_link*.c", "src/buster/linker/convert.c", true }','{ "src/buster/linker/convert*.c", "src/buster/linker/convert.c", true }'),
 ('{ "src/buster/compiler/foreign_link*.c", "src/buster/linker/convert_lanes.c", true }','{ "src/buster/linker/convert*.c", "src/buster/linker/convert_lanes.c", true }'),
 ('{ "src/buster/compiler/foreign_link*.c", "src/buster/compiler/foreign_link/x.c", false }','{ "src/buster/linker/convert*.c", "src/buster/linker/convert/x.c", false }'),
 ('{ "src/buster/compiler/foreign_link*.c", "src/buster/compiler/foreign_link.h", false }','{ "src/buster/linker/convert*.c", "src/buster/linker/convert.h", false }'),
 ('changes_expect(test, sources.count > 50, "the sources", text_c(directory));','changes_expect(test, sources.count > 10, "the sources", text_c(directory));'),
 ('changes_expect(test, regular_file(path_join(directory, text_c(unit))), "a benchmark\'s unit", text_c(unit));','changes_expect(test, regular_file(path_join(root, text_concat(text_c(BUSTER_CHANGES_UNITS), text_c(unit)))), "a benchmark\'s unit", text_c(unit));'),
])
edit('src/buster/tools/ci/changes.c',[
 ('[[:space:]]*[<"](buster/[^>"\\n]*)[>"]','[[:space:]]*[<"]((buster|tests)/[^>"\\n]*)[>"]'),
 ('if (text_starts_with(path_text, "buster/"))','if (text_starts_with(path_text, "buster/") || text_starts_with(path_text, "tests/"))'),
])
t=open(R+'src/buster/tools/ci/changes.c').read()
a='#define BUSTER_CHANGES_HOST_ISA "src/buster/isa.h"\n'
assert t.count(a)==1
t=t.replace(a,a+'''// Where the benchmarks that are units of their own are.
#define BUSTER_CHANGES_UNITS "src/buster/tools/dev/"
''')
open(R+'src/buster/tools/ci/changes.c','w').write(t)
edit('src/tests/tools/ci/vector-runtime.cjs',[("'../../.github/actions/vector-runtime/index.cjs'","'../../../../.github/actions/vector-runtime/index.cjs'",2)])
print('ci: done')
