# Hand edits, part 2: the tools that build two revisions, the cached helpers, memtrace, and small places in sources
import os,re
R='/home/user/wt-mod2/'
def edit(p,subs):
    t=open(R+p).read()
    for s in subs:
        a,b=s[0],s[1]; n=s[2] if len(s)>2 else 1
        c=t.count(a)
        if c!=n: raise SystemExit('%s: expected %d, found %d: %r'%(p,n,c,a[:160]))
        t=t.replace(a,b)
    open(R+p,'w').write(t)
open(R+'src/buster/tools/dev/revisions.h','w').write('''// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
// Where a revision has the files of the programs that ship, for the tools that build two of them (#6269): same-code.c and
// wf_bench's --sweep, --linker, --check-builds and --build-times. A revision from before Mod 2 of docs/structure.md has its
// files in other places and calls the drivers by other names.
//
// BUSTER_REVISION_PLACES is a command for a shell in the revision's tree. It sets
//
//   rev_cc rev_opt rev_cxx rev_ld rev_ldc   the programs' entry files
//   rev_flags                               the drivers' flags, a line for each driver
//   rev_name                                what the drivers' names begin with there
//   rev_pad                                 the padding that a comparison puts in front of a program's code
//   rev_cache                               the directory of build.sh's compiled helpers, in the user's cache
//
// It goes when no comparison reaches back that far any more.
#pragma once

#define BUSTER_REVISION_PLACES                                                                                                                                                \\
    "{ if [ -e src/buster/app/cc.c ]; then "                                                                                                                                  \\
    "rev_cc=src/buster/app/cc.c rev_opt=src/buster/app/opt.c rev_cxx=src/buster/app/cxx.c rev_ld=src/buster/app/ld.c rev_ldc=src/buster/app/ldc.c "                            \\
    "rev_flags=src/buster/app/drivers.flags rev_name=buster- rev_pad=src/buster/tools/dev/pad.c rev_cache=ci-tools-2; else "                                                  \\
    "rev_cc=tools/wavefront/wf_cc.c rev_opt=tools/wavefront/wf_opt_cc.c rev_cxx=tools/wavefront/wf_cxx.c rev_ld=src/buster/compiler/buster_ld.c "                              \\
    "rev_ldc=src/buster/compiler/buster_ld_client.c rev_flags=tools/wavefront/drivers.flags rev_name=buster-wf- rev_pad=tools/wavefront/wf_pad.c rev_cache=ci-tools; fi; } "

// The flags of a driver, `cc`, `opt` or `cxx`, from the revision's list: those that compile it, or those that link it.
#define BUSTER_REVISION_FLAGS(DRIVER, STEP) "$(sed -n \\"s/^${rev_name}" DRIVER " " STEP " //p\\" $rev_flags)"
''')
edit('src/buster/tools/ci/same-code.c',[
 ('#include "../dev/hot_functions.h"\n','#include "../dev/hot_functions.h"\n#include "../dev/revisions.h"\n'),
 ('''// A shipped program: how a tree at DIR/ARM makes its text ARM.s/NAME.s, and the program itself. The drivers' flags are in
// src/buster/app/drivers.flags, the linker's in its own build.
''','''// A shipped program: how a tree at DIR/ARM makes its text ARM.s/NAME.s, and the program itself. The drivers' flags are in
// their list, the linker's in its own build. revisions.h has the places in an old tree and a new one.
'''),
 ('    const char* unit;\n','    const char* unit; // of BUSTER_REVISION_PLACES\n'),
 ("bool driver; // wavefront driver built from each revision's src/buster/app/drivers.flags; false","bool driver; // wavefront driver built from each revision's drivers.flags; false"),
 ('{ "buster-cc", "src/buster/app/cc.c",','{ "buster-cc", "$rev_cc",'),
 ('{ "buster-opt", "src/buster/app/opt.c",','{ "buster-opt", "$rev_opt",'),
 ('{ "buster-cxx", "src/buster/app/cxx.c",','{ "buster-cxx", "$rev_cxx",'),
 ('{ "buster-ld", "src/buster/app/ld.c",','{ "buster-ld", "$rev_ld",'),
 ('{ "buster-ldc", "src/buster/app/ldc.c",','{ "buster-ldc", "$rev_ldc",'),
 ('same_text("%s/%s/" BUSTER_WF_DRIVER_FLAGS_PATH, directory, arms[arm])','same_text("%s/%s/%s", directory, arms[arm], wf_driver_flags_place(same_text("%s/%s", directory, arms[arm])))'),
 ('''"set -e; cd '%s/%s'; clang $(cat ../%s.out/host) %s -Isrc -fno-verbose-asm -S %s -o %s.s; clang''','''"set -e; cd '%s/%s'; " BUSTER_REVISION_PLACES "; clang $(cat ../%s.out/host) %s -Isrc -fno-verbose-asm -S %s -o %s.s; clang'''),
 ('''"set -e; cd '%s/%s'; tree=$(cat ../%s.out/tree); command=$(ninja -C $tree -f build-Release.ninja -t commands %s | grep -E -- ' -c .*/%s$'); "''','''"set -e; cd '%s/%s'; " BUSTER_REVISION_PLACES "; tree=$(cat ../%s.out/tree); command=$(ninja -C $tree -f build-Release.ninja -t commands %s | grep -E -- \\" -c .*/%s\\\\$\\"); "'''),
])
edit('src/buster/tools/dev/bench.c',[('#include "hot_functions.h"\n','#include "hot_functions.h"\n#include "revisions.h"\n')])
edit('src/buster/tools/dev/bench_sweep.c',[
 ('''"BUSTER_HOST_ARCH=znver5 ./build.sh print-host-flags | tr '\\\\0' ' ' > ../%s.host && test -s ../%s.host && "
''','''BUSTER_REVISION_PLACES "&& BUSTER_HOST_ARCH=znver5 ./build.sh print-host-flags | tr '\\\\0' ' ' > ../%s.host && test -s ../%s.host && "
'''),
 ('/buster/ci-tools/session-toolchain','/buster/$rev_cache/session-toolchain'),
 ('''"cd '%s/src-%s' && PATH=\\"$(cat ../%s.path):$PATH\\" && o=../%s/p%s && mkdir -p $o && "
                    "clang $(cat ../%s.host) %s -DBUSTER_WF_HOT_PAD_BYTES=%s -Isrc -c tools/wavefront/%s -o $o/%s.o && "''',
  '''"cd '%s/src-%s' && " BUSTER_REVISION_PLACES "&& PATH=\\"$(cat ../%s.path):$PATH\\" && o=../%s/p%s && mkdir -p $o && "
                    "clang $(cat ../%s.host) %s -DBUSTER_WF_HOT_PAD_BYTES=%s -Isrc -c %s -o $o/%s.o && "'''),
 ('''wfb_text("clang -DWF_PAD_BYTES=%s -c src/buster/tools/dev/pad.c", pad)''','''wfb_text("clang -DWF_PAD_BYTES=%s -c $rev_pad", pad)'''),
 ('wfb_text("%s/src-%s/" BUSTER_WF_DRIVER_FLAGS_PATH, directory, side)','wfb_text("%s/src-%s/%s", directory, side, wf_driver_flags_place(wfb_text("%s/src-%s", directory, side)))'),
 ('''wfs_driver_units[WFS_DRIVERS] = { "app/cc.c", "app/opt.c", "app/cxx.c" };''','''wfs_driver_units[WFS_DRIVERS] = { "$rev_cc", "$rev_opt", "$rev_cxx" }; // BUSTER_REVISION_PLACES knows where'''),
])
edit('src/buster/tools/dev/driver_flags.h',[
 ('#include <string.h>\n','#include <string.h>\n#include <unistd.h>\n'),
 ('// The most flags one line may have;','''// Where a revision from before #6269's move has it, and what the drivers' names begin with there.
#define BUSTER_WF_DRIVER_FLAGS_PATH_BEFORE "tools/wavefront/drivers.flags"
#define BUSTER_WF_DRIVER_PREFIX_BEFORE "buster-wf-"
#define BUSTER_WF_DRIVER_PREFIX "buster-"
// The most flags one line may have;'''),
 ('''// Reads PATH (a tree's src/buster/app/drivers.flags) and formats''','''// The path of drivers.flags below TREE, a checkout of any revision.
static inline const char* wf_driver_flags_place(const char* tree)
{
    char path[4096];
    const int length = snprintf(path, sizeof(path), "%s/" BUSTER_WF_DRIVER_FLAGS_PATH, tree);
    return length > 0 && (size_t)length < sizeof(path) && access(path, R_OK) == 0 ? BUSTER_WF_DRIVER_FLAGS_PATH : BUSTER_WF_DRIVER_FLAGS_PATH_BEFORE;
}

// Whether NAME, in some revision's list, is what DRIVER is called today.
static inline bool wf_driver_flags_names(const char* name, const char* driver)
{
    const size_t before = strlen(BUSTER_WF_DRIVER_PREFIX_BEFORE);
    const size_t now = strlen(BUSTER_WF_DRIVER_PREFIX);
    return strcmp(name, driver) == 0 || (strncmp(name, BUSTER_WF_DRIVER_PREFIX_BEFORE, before) == 0 && strncmp(driver, BUSTER_WF_DRIVER_PREFIX, now) == 0 && strcmp(name + before, driver + now) == 0);
}

// Reads PATH (a tree's drivers.flags, at wf_driver_flags_place) and formats'''),
 ('const bool is_target = ok && strcmp(name, driver) == 0;','const bool is_target = ok && wf_driver_flags_names(name, driver);'),
 ('const bool is_cc = ok && strcmp(name, "buster-cc") == 0;','const bool is_cc = ok && wf_driver_flags_names(name, "buster-cc");'),
])
edit('src/buster/tools/dev/bench_linker.c',[("grep 'buster_ld\\\\.c\\\\.o$')","grep -E '(app/ld|buster_ld)\\\\.c\\\\.o$')")])
edit('src/buster/tools/dev/bench_times.c',[
 ('{ "src/buster/lane.c" }','{ "src/buster/lane.c", "src/buster/compiler/lane.c" }'),
 ('{ "src/buster/linker/import.c" }','{ "src/buster/linker/import.c", "src/buster/compiler/import.c" }'),
 ('{ "src/buster/compiler/lower.c" }','{ "src/buster/compiler/lower.c", "src/buster/compiler/c_wavefront_lower.c" }'),
 ('''"cd '%s' && export BUSTER_TOOLCHAIN=path BUSTER_HOST_ARCH=znver5 && f=src/buster/app/drivers.flags && %s"
                    "if [ -e $f ] && [ ! -e build/drivers.ninja ]; then''','''"cd '%s' && export BUSTER_TOOLCHAIN=path BUSTER_HOST_ARCH=znver5 && " BUSTER_REVISION_PLACES "&& %s"
                    "if [ -e $rev_flags ] && [ ! -e build/drivers.ninja ]; then'''),
 ('''"for d in 'buster-cc wf_cc' 'buster-opt wf_opt_cc' 'buster-cxx wf_cxx'; do set -- $d; c=$(sed -n \\"s/^$1 compile //p\\" $f); l=$(sed -n \\"s/^$1 link //p\\" $f); "
''','''"for d in \\"cc $rev_cc\\" \\"opt $rev_opt\\" \\"cxx $rev_cxx\\"; do set -- $d; c=" BUSTER_REVISION_FLAGS("$1", "compile") "; l=" BUSTER_REVISION_FLAGS("$1", "link") "; "
'''),
 ('''|| l=$(sed -n 's/^buster-cc link //p' $f); "''','''|| l=" BUSTER_REVISION_FLAGS("cc", "link") "; "'''),
 ('''"printf 'build build/drivers/%%s.o: cc tools/wavefront/%%s.c\\\\n  flags = %%s %%s\\\\nbuild build/drivers/%%s: link build/drivers/%%s.o\\\\n  libs = %%s\\\\n' $2 $2 \\"$h\\" \\"$c\\" $1 $2 \\"$l\\"; "''',
  '''"printf 'build build/drivers/%%s.o: cc %%s\\\\n  flags = %%s %%s\\\\nbuild build/drivers/buster-%%s: link build/drivers/%%s.o\\\\n  libs = %%s\\\\n' $1 $2 \\"$h\\" \\"$c\\" $1 $1 \\"$l\\"; "'''),
])
# the compiled helpers: an old checkout beside a new one has its own
edit('build.sh',[
 ('    output="${XDG_CACHE_HOME:-$HOME/.cache}/buster/ci-tools/session-toolchain"\n','    # The 2: a checkout from before #6269\'s move compiles its own into ci-tools, which look for its files in other places.\n    output="${XDG_CACHE_HOME:-$HOME/.cache}/buster/ci-tools-2/session-toolchain"\n'),
])
edit('src/buster/tools/ci/session-toolchain.c',[('"%s/ci-tools/%s", cache_directory, name)','"%s/ci-tools-2/%s", cache_directory, name)'),('"%s/ci-tools", cache_directory)','"%s/ci-tools-2", cache_directory)')])
edit('src/buster/tools/ci/build_regression.c',[('"*/ci-tools/*"','"*/ci-tools-2/*"'),('"%s/buster/ci-tools/hosted-release"','"%s/buster/ci-tools-2/hosted-release"')])
edit('docs/commands/build.md',[('/buster/ci-tools/session-toolchain" stage)','/buster/ci-tools-2/session-toolchain" stage)')])
# memtrace: the Pin tool's makefile
edit('src/buster/tools/dev/memtrace.c',[
 ('realpath("tools/wavefront", source)','realpath("src/buster/tools/dev", source)'),
 ('"cannot resolve tools/wavefront (run from','"cannot resolve src/buster/tools/dev (run from'),
 ('"TOOL_ROOTS := wf_memtrace\\n"','"TOOL_ROOTS := memtrace_pin\\n"'),
 ('"$(OBJDIR)wf_memtrace$(OBJ_SUFFIX): %s/wf_memtrace.h\\n"','"$(OBJDIR)memtrace_pin$(OBJ_SUFFIX): %s/memtrace.h\\n"'),
 ('"obj-intel64/wf_memtrace.so"','"obj-intel64/memtrace_pin.so"'),
 ('"%s/obj-intel64/wf_memtrace.so"','"%s/obj-intel64/memtrace_pin.so"'),
])
# comments
edit('src/buster/compiler/engine.h',[('// a tile goes to cxx_text.c instead of the lowering.','// a tile goes to compiler/cxx/ instead of the lowering.')])
edit('src/buster/tools/dev/call_graph.c',[('in the wavefront engine (c_wavefront*.c), checked','in the wavefront engine (src/buster/compiler/), checked')])
edit('src/tests/fuzz.c',[("A malformed object is normal; foreign_*' helpers record","A malformed object is normal; the linker's helpers record")])
edit('src/tests/linker/link_program.c',[('''of the linker (link.c, import.c, foreign*.c and
// linker/write.c). link_program_generate makes''','''of the linker (src/buster/linker/).
// link_program_generate makes''')])
# CMake
edit('CMakeLists.txt',[('''foreach(driver wf_cc wf_opt_cc wf_driver)
    buster_capture(tools/wavefront/${driver}.c "${call_graph}/wavefront/${driver}.ll")
endforeach()
''','''buster_capture(src/buster/app/cc.c "${call_graph}/wavefront/wf_cc.ll")
buster_capture(src/buster/app/opt.c "${call_graph}/wavefront/wf_opt_cc.ll")
buster_capture(src/tests/compiler/driver.c "${call_graph}/wavefront/wf_driver.ll")
''')])
edit('cmake/BusterSettings.cmake',[('link_benchmark.c tools/dev/write_benchmark.c tools/dev/resolve_benchmark.c\n','link_benchmark.c write_benchmark.c resolve_benchmark.c\n')])
# wf_gates: no include path of its own any more, and B2's checker by paths
p='src/tests/compiler/gates.c'; t=open(R+p).read()
t,n=re.subn(r'\n    av\[\d+\]\[k\+\+\] = wf_inc;','',t)
if n!=8: raise SystemExit('wf_inc: %d'%n)
open(R+p,'w').write(t)
edit(p,[
 ('    char wf_inc[PATH_MAX + 24];\n',''),
 ('    snprintf(wf_inc, sizeof(wf_inc), "-I%s/tools/wavefront", cfg->repo);\n',''),
 ('''// Whether FILE, compiled alone, includes under src/ nothing but the N files ALLOWED names, itself among them. NEVER, if
// not NULL, names two more it may not include, for a file whose other includes are its own business (N is 0 then).
''','''// Whether FILE, compiled alone, includes under src/ nothing but the N files ALLOWED names, itself among them. NEVER, if
// not NULL, names two more it may not include, for a file whose other includes are its own business (N is 0 then). All are
// paths below src/buster/.
'''),
 ('''    char src[PATH_MAX], src_inc[PATH_MAX + 8], deps[PATH_MAX], log[PATH_MAX];
    snprintf(src, sizeof(src), "%s/src/buster/compiler/%s", cfg->repo, file);
    snprintf(src_inc, sizeof(src_inc), "-I%s/src", cfg->repo);
    snprintf(deps, sizeof(deps), "%s/%s.d", cfg->tmp_dir, file);
    snprintf(log, sizeof(log), "%s/%s.log", cfg->tmp_dir, file);
''','''    char src[PATH_MAX], src_inc[PATH_MAX + 8], deps[PATH_MAX], log[PATH_MAX], root[PATH_MAX];
    const char* const base = strrchr(file, '/') + 1;
    const int root_length = snprintf(root, sizeof(root), "%s/src/buster/", cfg->repo);
    snprintf(src, sizeof(src), "%s%s", root, file);
    snprintf(src_inc, sizeof(src_inc), "-I%s/src", cfg->repo);
    snprintf(deps, sizeof(deps), "%s/%s.d", cfg->tmp_dir, base);
    snprintf(log, sizeof(log), "%s/%s.log", cfg->tmp_dir, base);
'''),
 ('''        const char* const slash = strrchr(path, '/');
        const char* const name = slash != NULL ? slash + 1 : path;
        bool listed = n == 0u || slash == NULL;
''','''        const char* const name = strncmp(path, root, (size_t)root_length) == 0 ? path + root_length : path;
        bool listed = n == 0u || strchr(path, '/') == NULL;
'''),
])
edit('docs/commands/wavefront-optimizer.md',[('-Wno-unused-function -Isrc \\\n      -Itools/wavefront src/tests/compiler/opt/b2.c','-Wno-unused-function -Isrc \\\n      src/tests/compiler/opt/b2.c'),
 ('-Wno-unused-function -Isrc -Itools/wavefront \\\n','-Wno-unused-function -Isrc \\\n')])
edit('docs/cxx-rust-frontends.md',[('''New files go in `src/buster/compiler/` as `wf_sem*.c`, `cxx_*.c` and `rs_*.c`. Separate drivers
build `buster-cxx` and `buster-wf-rs`, so C's executable doesn't grow.''','''New files go in `sem/`, `cxx/` and `rust/` below `src/buster/compiler/`. Separate drivers build
`buster-cxx` and `buster-rs`, so C's executable doesn't grow.''')])
print('tools: done')
