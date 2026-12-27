# Hand edits, part 4: the source checks, the inventory, CI fixtures, and two tests that the style check covers now
R='/home/user/wt-mod2/'
def edit(p,subs):
    t=open(R+p).read()
    for s in subs:
        a,b=s[0],s[1]; n=s[2] if len(s)>2 else 1
        c=t.count(a)
        if c!=n: raise SystemExit('%s: expected %d, found %d: %r'%(p,n,c,a[:160]))
        t=t.replace(a,b)
    open(R+p,'w').write(t)
LIST="git ls-files -z -- 'src/*.[ch]' ':!src/samples' ':!src/tests/tools/ci'"
OLD="git ls-files -z -- 'src/*.[ch]' 'tools/*.[ch]'"
edit('.github/workflows/9700x.yml',[(OLD,LIST)])
edit('src/buster/tools/ci/single_return.c',[(OLD,LIST,4)])
edit('src/tests/tools/ci/source-checks.c',[(OLD,LIST,3)])
edit('docs/commands/ci.md',[
 (OLD,LIST),
 ('over every tracked C file under `src/` and `tools/` (#5182).','over every tracked C file under `src/` (#5182), but for the samples and the\n  programs in `src/tests/tools/ci/`.'),
 ('(#5338, part of #5337). In C files under `src/` and `tools/` it checks','(#5338, part of #5337). In C files under `src/`, with the same two exceptions, it checks'),
 ('with a file extension that those files\' comments or a Markdown file name and\n  Git doesn\'t track;','with a file extension that those files\' comments or a Markdown file name and\n  Git doesn\'t track, also one without its `src/buster/` or `src/` in front (`linker/gc.c`, `tests/lane.c`);'),
])
edit('src/buster/tools/ci/style.c',[
 ('''// The length of the repository root directory that starts the bytes, or 0.
static size_t style_root_length(const char* bytes, size_t length)
{
    static const char* const roots[] = {
        "src/",
        "tools/",
        "docs/",
        "cmake/",
        "tests/",
        "web/",
        ".github/",
        ".githooks/",
        ".claude/",
        ".agents/",
    };
''','''// The length of the directory that starts the bytes, or 0: one of the root's, or one below src/buster/ or src/, which a text may
// leave out (style_is_there).
static size_t style_root_length(const char* bytes, size_t length)
{
    static const char* const roots[] = {
        "src/",
        "docs/",
        "cmake/",
        "web/",
        ".github/",
        ".githooks/",
        ".claude/",
        ".agents/",
        "app/",
        "compiler/",
        "linker/",
        "tools/",
        "tests/",
        "samples/",
    };
'''),
 ('''// Reports the repository paths these bytes name that aren't tracked.''','''// Whether a path is tracked as it stands, or below src/buster/ or src/.
static bool style_is_there(const Style* style, const char* path, size_t length)
{
    static const char* const above[] = { "", "src/buster/", "src/" };
    bool there = false;
    for (size_t i = 0; !there && i < sizeof(above) / sizeof(above[0]); i += 1)
    {
        char full[1024];
        const int written = snprintf(full, sizeof(full), "%s%.*s", above[i], (int)length, path);
        there = written > 0 && (size_t)written < sizeof(full) && style_tracked(style, full, (size_t)written);
    }
    return there;
}

// Reports the repository paths these bytes name that aren't tracked.'''),
 ('if (!pattern && !style_tracked(style, bytes + i, trimmed - i) && style_path_is_missing','if (!pattern && !style_is_there(style, bytes + i, trimmed - i) && style_path_is_missing'),
 ('''// Scans one file by its kind: a C source under src/ or tools/, a Markdown file, or nothing.
''','''// Scans one file by its kind: a C source under src/ that is no sample and no program of src/tests/tools/ci/, a Markdown file, or
// nothing.
'''),
 ('''    bool source = (style_has_prefix(path, "src/") || style_has_prefix(path, "tools/")) && (style_has_suffix(path, ".c") || style_has_suffix(path, ".h"));
''','''    bool covered = style_has_prefix(path, "src/") && !style_has_prefix(path, "src/samples/") && !style_has_prefix(path, "src/tests/tools/ci/");
    bool source = covered && (style_has_suffix(path, ".c") || style_has_suffix(path, ".h"));
'''),
 ('''a build path build/src/gone.c and -Isrc/gone.h.\\n",''','''a build path build/src/gone.c and -Isrc/gone.h.\\n"
        "Without the first directories, linker/gc.c and `tests/lane.c`.\\n",'''),
 ('''        3,
        "See `src/gone.c`, and docs/gone.md.\\nAlso src/buster/tools/ci/gone.sh\\n",''','''        5,
        "See `src/gone.c`, and docs/gone.md.\\nAlso src/buster/tools/ci/gone.sh\\nand linker/gone.c and tests/style.c.\\n",'''),
 ('''        style_track(&style, "src/buster/tools/ci/style.c");
''','''        style_track(&style, "src/buster/tools/ci/style.c");
        style_track(&style, "src/buster/linker/gc.c");
        style_track(&style, "src/tests/lane.c");
'''),
])
# the inventory: samples of the tools have to be reached too
edit('src/buster/tools/ci/inventory.c',[
 ('''    else if (slice_starts(name, "src/tests/tools/ci/"))
    {''','''    else if (slice_starts(name, "src/tests/tools/ci/") || slice_starts(name, "src/samples/tools/ci/"))
    {'''),
 ('''    static const char* const directories[] = { "src/tests/tools/ci", "src/buster/tools/ci" };
''','''    static const char* const directories[] = { "src/tests/tools/ci", "src/samples/tools/ci", "src/buster/tools/ci" };
    const size_t tools = sizeof(directories) / sizeof(directories[0]) - 1;
'''),
 ('''        const size_t colon = slice_find(way->text, ": src/tests/tools/ci/");
''','''        const size_t test = slice_find(way->text, ": src/tests/tools/ci/");
        const size_t colon = test != SIZE_MAX ? test : slice_find(way->text, ": src/samples/tools/ci/");
'''),
 ('''    for (size_t d = 0; d < 2; d += 1)
    {
        char** names = directory_names(facts->root, directories[d], d == 0 ? "" : ".c");
''','''    for (size_t d = 0; d <= tools; d += 1)
    {
        char** names = directory_names(facts->root, directories[d], d != tools ? "" : ".c");
'''),
 ('''.needed = d == 0 };''','''.needed = d != tools };'''),
 ('''// No test stands there unrun: each file of src/tests/tools/ci is reached from a workflow or a row, each test command of
// build/compiler has a row, and each workflow that is only called has a caller.
''','''// No test stands there unrun: each file of src/tests/tools/ci and each sample of src/samples/tools/ci is reached from a workflow
// or a row, each test command of build/compiler has a row, and each workflow that is only called has a caller.
'''),
])
edit('src/tests/tools/ci/evidence-fixtures.c',[
 ('''        bool source = length >= 4 && memcmp(path, "src/", 4) == 0 &&
''','''        // The tools, the tests and the samples are below src/ too.
        static const char* const infrastructure[] = { "src/buster/tools/", "src/tests/", "src/samples/" };
        bool product = true;
        for (size_t i = 0; i < sizeof(infrastructure) / sizeof(infrastructure[0]); i += 1)
        {
            const size_t prefix = strlen(infrastructure[i]);
            product = product && !(length >= prefix && memcmp(path, infrastructure[i], prefix) == 0);
        }
        bool source = product && length >= 4 && memcmp(path, "src/", 4) == 0 &&
'''),
])
edit('src/tests/tools/ci/campaign-transport.c',[('d src f src/fixture.c d tools d src/buster/tools/ci','d src f src/fixture.c d src/buster d src/buster/tools d src/buster/tools/ci',2)])
edit('src/tests/compiler/manifest_tool.c',[('''                    if (f == 0u) jobs[count].source = copy;
                    else if (f == 1u) jobs[count].object = copy;
                    else if (f == 2u) jobs[count].dep = copy;
                    else if (f == 3u) jobs[count].target = copy;
                    else jobs[count].request = copy;
''','''                    char** const texts[] = { &jobs[count].source, &jobs[count].object, &jobs[count].dep, &jobs[count].target, &jobs[count].request };
                    *texts[f] = copy;
''')])
p='src/tests/linker/daemon.c'; t=open(R+p).read()
if t.count('BUSTER_DAEMON_TEST_')!=0: raise SystemExit('daemon.c has the prefix already')
open(R+p,'w').write(t.replace('DAEMON_TEST_','BUSTER_DAEMON_TEST_'))
p='src/tests/linker/client.c'
t=open(R+p).read()
if t.count('BUSTER_CLIENT_TEST_')!=0: raise SystemExit('client.c has the prefix already')
open(R+p,'w').write(t.replace('CLIENT_TEST_','BUSTER_CLIENT_TEST_'))
edit('src/tests/tools/ci/modules/modules.txt',[('''# A small program for `modules --self-test` (src/buster/tools/ci/modules.c), whose cases change these files in memory, one
# at a time.
''','''# A small program for `modules --self-test` (src/buster/tools/ci/modules.c), whose cases change it in memory, one at a time.
''')])
edit('src/tests/compiler/gates_driver.c',[('strncmp(text, "buster-cc: error: ", 21u) != 0','strncmp(text, "buster-cc: error: ", sizeof("buster-cc: error: ") - 1u) != 0')])
print('checks: done')
edit('src/tests/inventory.txt',[('''  today    hosted-correctness.yml draw-1: Set fatal sanitizer policy and verify every enabled detector
''','''  today    hosted-correctness.yml draw-1: Set fatal sanitizer policy and verify every enabled detector
  today    src/buster/tools/ci/sanitizers.c: src/samples/tools/ci/sanitizers
''')])
edit('src/buster/tools/ci/inventory.c',[
 ('''"            'three|clang src/tests/tools/ci/three.c -o \\"$T/three\\" && \\"$T/three\\"'\\n''','''"            'three|clang src/tests/tools/ci/three.c -o \\"$T/three\\" && \\"$T/three\\" src/samples/tools/ci/rows'\\n'''),
 ('''        { "src/tests/tools/ci/data/one", "\\n" },
''','''        { "src/tests/tools/ci/data/one", "\\n" },
        { "src/samples/tools/ci/rows/one", "\\n" },
'''),
 ('''        { { "src/tests/tools/ci/four.c", "int main(void)\\n" }, "src/tests/tools/ci/four.c: this tool finds nothing" },
''','''        { { "src/tests/tools/ci/four.c", "int main(void)\\n" }, "src/tests/tools/ci/four.c: this tool finds nothing" },
        { { "src/samples/tools/ci/unread/one", "\\n" }, "src/samples/tools/ci/unread: this tool finds nothing" },
'''),
])
