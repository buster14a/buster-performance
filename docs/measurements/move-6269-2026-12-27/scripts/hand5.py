# Hand edits, part 5: the CI tools that read or build other revisions (/bench, the nightly, the parents' objects)
R='/home/user/wt-mod2/'
def edit(p,subs):
    t=open(R+p).read()
    for s in subs:
        a,b=s[0],s[1]; n=s[2] if len(s)>2 else 1
        c=t.count(a)
        if c!=n: raise SystemExit('%s: expected %d, found %d: %r'%(p,n,c,a[:160]))
        t=t.replace(a,b)
    open(R+p,'w').write(t)
B='src/buster/tools/ci/build-benchmarks.c'
t=open(R+B).read()
i=t.index('// The flags of the drivers of a tree from before drivers.flags (#5964):'); j=t.index('static const char* driver_flags_source(const char* path)')
t=t[:i]+'''// Where a tree has the drivers, the tools that measure them and the drivers' flags: since the move of Mod 2 of #6269, or before
// it. The nightly's pairs and /bench build trees of both.
typedef struct WavefrontLayout WavefrontLayout;
struct WavefrontLayout
{
    const char* flags;
    const char* compact_name; // buster-cc's in the flags
    const char* driver;
    const char* compact;
    const char* gates;
    const char* bench;
};

static const WavefrontLayout wavefront_layouts[2] = {
    {
        .flags = BUSTER_WF_DRIVER_FLAGS_PATH,
        .compact_name = "buster-cc",
        .driver = "src/tests/compiler/driver.c",
        .compact = "src/buster/app/cc.c",
        .gates = "src/tests/compiler/gates.c",
        .bench = "src/buster/tools/dev/bench.c",
    },
    {
        .flags = "tools/wavefront/drivers.flags",
        .compact_name = "buster-wf-cc",
        .driver = "tools/wavefront/wf_driver.c",
        .compact = "tools/wavefront/wf_cc.c",
        .gates = "tools/wavefront/wf_gates.c",
        .bench = "tools/wavefront/wf_bench.c",
    },
};

static const WavefrontLayout* tree_layout(const char* path)
{
    char compact[4096];
    format_text(compact, sizeof(compact), "%s/%s", path, wavefront_layouts[0].compact);
    return &wavefront_layouts[access(compact, F_OK) == 0 ? 0 : 1];
}

// The flags of the drivers of a tree from before drivers.flags (#5964): those the guide's recipe had when the file was
// added. Frozen: a change to a driver's flags is made in src/buster/app/drivers.flags alone. An older tree's own recipe
// may have had fewer (before #5821 and #5823, for example), so a comparison with one can't qualify a change to them.
static const char fixed_driver_flags[] =
    "buster-wf compile -O3 -fno-strict-aliasing -Wall -Wextra -Werror -mllvm -enable-ipra -mllvm -phi-node-folding-threshold=8 "
    "-mllvm -two-entry-phi-node-folding-threshold=16 -mllvm -enable-ext-tsp-block-placement -mllvm -inline-threshold=100 -fno-pie\\n"
    "buster-wf link -no-pie -lm\\n"
    "buster-wf-cc compile -O3 -fno-strict-aliasing -Wall -Wextra -Werror -mllvm -enable-ipra -mllvm -phi-node-folding-threshold=8 "
    "-mllvm -two-entry-phi-node-folding-threshold=16 -mllvm -enable-ext-tsp-block-placement -mllvm -inline-threshold=100 -fno-pie\\n"
    "buster-wf-cc link -static -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start\\n";

// Whether the tree at PATH has its drivers' flags, or is built with the fixed copy above. Only a missing file is one from
// before it: a file that is there and can't be used fails the build.
static bool tree_has_driver_flags(const char* path)
{
    char list[4096];
    format_text(list, sizeof(list), "%s/%s", path, tree_layout(path)->flags);
    struct stat info;
    return lstat(list, &info) == 0 || errno != ENOENT;
}

'''+t[j:]
open(R+B,'w').write(t)
CONFIG_OLD='cmake src/buster/tools/codegen src/buster/tools/ci/{session-toolchain,hosted-release,setup-build-tools,install-hosted-tools}.c src/buster/tools/ci/hosted-tools.lock |'
CONFIG_NEW='cmake {src/buster/,}tools/codegen {src/buster/,}tools/ci/{session-toolchain,hosted-release,setup-build-tools,install-hosted-tools}.c {src/buster/,}tools/ci/hosted-tools.lock |'
edit(B,[
 ('''        "set -euo pipefail; git -C %s ls-tree -rz %s -- build.sh CMakeLists.txt CMakePresets.json cmake src/buster/tools/codegen "
        "src/buster/tools/ci/{session-toolchain,hosted-release,setup-build-tools,install-hosted-tools}.c src/buster/tools/ci/hosted-tools.lock | "
''','''        // A commit from before #6269's move has these files where the second paths are.
        "set -euo pipefail; git -C %s ls-tree -rz %s -- build.sh CMakeLists.txt CMakePresets.json cmake {src/buster/,}tools/codegen "
        "{src/buster/,}tools/ci/{session-toolchain,hosted-release,setup-build-tools,install-hosted-tools}.c {src/buster/,}tools/ci/hosted-tools.lock | "
'''),
 ('''        ok = wf_driver_flags_read(BUSTER_WF_DRIVER_FLAGS_PATH, text, capacity);
''','''        ok = wf_driver_flags_read(tree_layout(".")->flags, text, capacity);
'''),
 ('''        fprintf(stderr, "build-benchmarks: " BUSTER_WF_DRIVER_FLAGS_PATH " has no usable list for %s\\n", driver);
''','''        fprintf(stderr, "build-benchmarks: %s has no usable list for %s\\n", tree_layout(".")->flags, driver);
'''),
 ('''    static const char* const none[] = { NULL };
    bool ok = read_driver_flags("buster-wf", driver_text, sizeof(driver_text), &driver) &&
              read_driver_flags("buster-cc", compact_text, sizeof(compact_text), &compact) &&
''','''    static const char* const none[] = { NULL };
    const WavefrontLayout* layout = tree_layout(".");
    bool ok = read_driver_flags("buster-wf", driver_text, sizeof(driver_text), &driver) &&
              read_driver_flags(layout->compact_name, compact_text, sizeof(compact_text), &compact) &&
'''),
 ('directory, "buster-wf", "src/tests/compiler/driver.c", static_link','directory, "buster-wf", layout->driver, static_link'),
 ('directory, "buster-cc", "src/buster/app/cc.c", none','directory, "buster-cc", layout->compact, none'),
 ('directory, "wf_gates", "src/tests/compiler/gates.c", tool','directory, "wf_gates", layout->gates, tool'),
 ('directory, "wf_bench", "src/buster/tools/dev/bench.c", tool','directory, "wf_bench", layout->bench, tool'),
 ('''                    "the tree has no " BUSTER_WF_DRIVER_FLAGS_PATH ". Its own recipe may have differed, so this comparison can't qualify a change to the flags.\\n", side);
''','''                    "the tree has no %s. Its own recipe may have differed, so this comparison can't qualify a change to the flags.\\n", side, tree_layout(path)->flags);
'''),
])
edit('src/buster/tools/ci/campaign-worker.c',[(CONFIG_OLD,CONFIG_NEW)])
F='src/tests/tools/ci/build-benchmarks-fixtures.c'
edit(F,[
 ('''    must_bash("git -C \\"$repo\\" add build.sh tools/wavefront && git''','''    must_bash("git -C \\"$repo\\" add build.sh src && git'''),
 ('''// Each tree's drivers are built with that tree's drivers.flags and its build.sh's host flags (#5964). BEFORE has no
// drivers.flags: it gets the fixed copy, and the log and the summary say so.
''','''// Each tree's drivers are built with that tree's drivers.flags and its build.sh's host flags (#5964). BEFORE is from before
// #6269's move, so its files are elsewhere, and it has no drivers.flags: it gets the fixed copy, and the log and the summary
// say so.
'''),
 ('''        "-mllvm -inline-threshold=100 -fno-pie -Isrc src/buster/app/cc.c -o buster-cc -static -Wl,--wrap=__register_frame_info "
''','''        "-mllvm -inline-threshold=100 -fno-pie -Isrc tools/wavefront/wf_cc.c -o buster-cc -static -Wl,--wrap=__register_frame_info "
'''),
 ('''    clean_recorded_builds();

    // A list that is there and can't be used fails, and never falls back.
''','''    clean_recorded_builds();

    // A tree from before the move with flags of its own, whose list has buster-cc's old name.
    export_env("before", before);
    must_bash("git -C \\"$repo\\" worktree add -q --detach \\"$temporary/old\\" \\"$before\\" && cd \\"$temporary/old\\" && "
        "printf 'buster-wf compile -O2\\\\nbuster-wf link -lm\\\\nbuster-wf-cc compile -O2 -mllvm -old\\\\nbuster-wf-cc link -static -Wl,-e,old\\\\n' > tools/wavefront/drivers.flags && "
        "git add tools && git -c user.name=Fixture -c user.email=fixture@example.invalid commit -qm old", "a tree from before the move");
    char* old = cap_bash("git -C \\"$temporary/old\\" rev-parse HEAD");
    must_bash("git -C \\"$repo\\" worktree remove --force \\"$temporary/old\\"", "the tree's checkout");
    write_text(summary, "");
    if (prepare_with_recorded_clang("driver-flags-old", old) != 0)
    {
        fail_fixture("prepare failed with a base from before the move");
    }
    expect_recorded("base -march=x86-64-v4 -mtune=znver5 -O2 -mllvm -old -Isrc tools/wavefront/wf_cc.c -o buster-cc -static -Wl,-e,old");
    expect_recorded("base -march=x86-64-v4 -mtune=znver5 -O2 -Wall -Wextra -Werror -static -Isrc tools/wavefront/wf_bench.c -o wf_bench -lm");
    must_bash("test ! -s \\"$GITHUB_STEP_SUMMARY\\"", "a tree from before the move with its own flags needs no note");
    clean_recorded_builds();
    free(old);

    // A list that is there and can't be used fails, and never falls back.
'''),
 ('''    must_bash("mkdir -p \\"$repo/cmake\\" \\"$repo/src/buster/tools/ci\\" \\"$repo/tools/wavefront\\" \\"$repo/src\\" \\"$temporary/runner\\" && cp''','''    // The first commit is from before #6269's move, and the next one moves its files.
    must_bash("mkdir -p \\"$repo/cmake\\" \\"$repo/src/buster/tools/ci\\" \\"$repo/tools/wavefront\\" \\"$temporary/runner\\" && cp'''),
 ('''    must_bash("printf 'int main(void) { return 0; }\\\\n' > \\"$repo/src/tests/compiler/driver.c\\" && "
        "printf 'void wf_cc_start(void) {}\\\\nint main(void) { return 0; }\\\\n' > \\"$repo/src/buster/app/cc.c\\" && "
        "printf 'int main(void) { return 0; }\\\\n' > \\"$repo/src/tests/compiler/gates.c\\" && "
        "printf 'int main(void) { return 0; }\\\\n' > \\"$repo/src/buster/tools/dev/bench.c\\"", "fixture wavefront sources");
''','''    must_bash("cd \\"$repo/tools/wavefront\\" && printf 'int main(void) { return 0; }\\\\n' | tee wf_driver.c wf_gates.c > wf_bench.c && "
        "printf 'void wf_cc_start(void) {}\\\\nint main(void) { return 0; }\\\\n' > wf_cc.c", "fixture wavefront sources");
'''),
 ('''    must_bash("printf 'int candidate;\\\\n' > \\"$repo/candidate.c\\" && git''','''    must_bash("cd \\"$repo\\" && mkdir -p src/buster/app src/buster/tools/dev src/tests/compiler && git mv tools/wavefront/wf_cc.c src/buster/app/cc.c && "
        "git mv tools/wavefront/wf_driver.c src/tests/compiler/driver.c && git mv tools/wavefront/wf_gates.c src/tests/compiler/gates.c && "
        "git mv tools/wavefront/wf_bench.c src/buster/tools/dev/bench.c && "
        "printf 'buster-wf compile -O1\\nbuster-wf link -lm\\nbuster-cc compile -O1\\nbuster-cc link -static -Wl,-e,wf_cc_start\\n' > src/buster/app/drivers.flags && git add src", "the move");
    must_bash("printf 'int candidate;\\\\n' > \\"$repo/candidate.c\\" && git'''),
])
edit('src/buster/tools/ci/bench-run-worker.c',[('"src/buster/compiler/*benchmark*.c", "src/buster/compiler/*measure*.c"','"src/buster/tools/dev/*benchmark*.c", "src/buster/tools/dev/*measure*.c"')])
edit('src/tests/tools/ci/bench-run.c',[('snprintf(dir, sizeof(dir), "%s/src/buster/compiler", repo);','snprintf(dir, sizeof(dir), "%s/src/buster/tools/dev", repo);')])
edit('src/tests/tools/ci/hosted-product.c',[("'%s/src/buster/tools/ci' '%s/src/buster/compiler' '%s/bin'","'%s/src/buster/tools/ci' '%s/src/buster' '%s/bin'")])
edit('src/buster/tools/ci/parent-objects.c',[
 ('"*/CMakeFiles/buster_*.dir/Release/src/buster/compiler/*.c.o"','"*/CMakeFiles/buster_*.dir/Release/src/*.c.o"'),
 ('"*/CMakeFiles/buster-ld.dir/Release/src/buster/app/ld.c.o"','"*/CMakeFiles/buster-ld.dir/Release/src/*.c.o"'),
])
edit('src/buster/tools/ci/nightly-worker.c',[
 ('''"--diff-filter=A", "--format=%H", "main", "--", "src/buster/tools/ci/nightly.c", NULL''','''"--diff-filter=A", "--format=%H", "main", "--", "src/buster/tools/ci/nightly.c", "tools/ci/nightly.c", NULL'''),
 ('''                    char blob_key[128];
                    format_text(blob_key, sizeof(blob_key), "%s:src/buster/tools/ci/nightly.c", commit);
                    char* blob_arguments[] = { "git", "-C", history, "rev-parse", blob_key, NULL };
                    int blob_status = 1;
                    char* blob = capture_argv(blob_arguments, NULL, NULL, 0, &blob_status);
''','''                    // A state from before #6269's move has its worker at the second path.
                    static const char* const places[] = { "src/buster/tools/ci/nightly.c", "tools/ci/nightly.c" };
                    int blob_status = 1;
                    char* blob = NULL;
                    for (size_t place = 0; blob_status != 0 && place < sizeof(places) / sizeof(places[0]); place += 1)
                    {
                        char blob_key[128];
                        format_text(blob_key, sizeof(blob_key), "%s:%s", commit, places[place]);
                        char* blob_arguments[] = { "git", "-C", history, "rev-parse", "-q", "--verify", blob_key, NULL };
                        free(blob);
                        blob = capture_argv(blob_arguments, NULL, NULL, 0, &blob_status);
                    }
'''),
])
print('revisions: done')
