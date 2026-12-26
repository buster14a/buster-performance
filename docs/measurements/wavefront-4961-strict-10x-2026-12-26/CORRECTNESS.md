# Which correctness claims the measurements support

The requirement is the same language, diagnostics, target ABI, object format, command line and work. A fast experiment with a changed result is not a contender. Acceptance here is bounded differential evidence. No prototype is a production patch. In particular, a comparison to main cannot establish correctness on a case main gets wrong.

## Checks on the measurement machine

* Every `.pair` starts each project and pad with **new files**, checking both executable copies' success and the ordered SHA-256 digest of all objects. The digest hashes the concatenated 64-character hexadecimal digests in input order. The driver enforces it across arms and across placements. The timer then uses the usual existing files on a private tmpfs. Compilation, output writes and close are part of the call. Timed outputs are overwritten on the next call. The hashes describe the untimed validation invocations, not a readback after every timing sample.
* The linker embeds `__TIME__`. The real timed command uses the live clock. The linker's paired preflight only fixes it at 12:34:56 on **both** arms. See [commands/io.cmd](commands/io.cmd) and the raw `time?`, `delta?`, `live?` and `fixed?` files for the isolation. Compare actual arguments within a campaign since file names and dates can also affect digests.
* [Batch](data/batch.hashes), [fresh](data/cold.hashes) and [independent batch](data/strict.hashes) include individual object sizes and hashes for the inventory runs. The independent batch and fresh counts match TU for TU, including entered headers, tokens, body lengths, machine operations and emitted bytes. The shipping native batch takes the compiler's ordinary reuse opportunities. Only changes at the same reuse policy are compared.

## Untimed local checks

I also ran a second header environment, with the same project sources, Clang resource path and Debian development headers. These tests are separate from all speed comparisons. Commands below continue from [BUILD.md](BUILD.md). Use a new disposable directory. Debian package identities for the GUI headers are in [tests/headers.sha](tests/headers.sha). Extract them with `dpkg-deb -x` into `gui`. Existing system installations work if the include options in the local test driver are adjusted.

### Language and execution

See [fixtures](tests/fixtures.tsv) and the matching [baseline summaries](tests/stock.txt). The six groups cover 67 required diagnostics and 28 valid controls, 26 malformed conditionals plus legal examples, pragmas, preprocessing tokens, 23,176 semantic cells and 227 value units plus tile/feature/refusal checks. The semantic baseline has 7,397 known failures. The token comparison has 118 known failures. Zero new failures is the relevant differential result. [A second set of checks](VALIDATION.md) adds ten groups on 37 drivers and 1,500 ABI signatures on 27 drivers. These tests cover selected portions of the production gate.

[lab/challenges.c](lab/challenges.c) generates source, never performance inputs. [lab/prove.c](lab/prove.c) runs Clang and GCC as independent witnesses and compares each candidate's object bytes, exit and result. It covers serial member and pointer dependencies, conditional runs with barriers, overlapping definitions and uses, capacity growth through an included header, comments, splice hazards and operator precedence. For each tested compiler it runs five families at three sizes with four seeds and repeats the smallest at ten tile cut positions for one seed. The 110 cases per build are in `tests/stress*.tsv`. The first run includes 17 builds. Subsequent runs extend the same corpus to the remaining builds.

```bash
S=$PWD
B=$(cd ../buster && pwd)
export TMPDIR=/tmp WF_CHECK_HEADERS=$(clang -print-resource-dir)/include
(
    cd "$B"
    read -r -a oflags < <(sed -n 's/^buster-wf-opt compile //p' tools/wavefront/drivers.flags)
    read -r -a olink < <(sed -n 's/^buster-wf-opt link //p' tools/wavefront/drivers.flags)
    clang "${zen[@]}" "${oflags[@]}" -Isrc tools/wavefront/wf_opt_cc.c -o "$S/bin/buster-wf-opt" "${olink[@]}"
    for driver in buster-wf-cc rank rule edge circuit guard ledger2 join feed words packet vault bank drawer window folio stripe rowone deferred arch slot slotall plane duet sleeve ordinal relay frames descent quotient inset region ridge shelf catalog pending atlas hinge weave berth; do
        export WF_CHECK_DRIVER="$S/bin/$driver"
        for name in required cond pragma pptok sema values; do
            timeout 340 "$S/bin/wf_gates" --fixture "$name" "$S/bin/include-path" "$(command -v clang)" >"$S/tests/$driver-$name.log" 2>&1
            tail -1 "$S/tests/$driver-$name.log"
        done
    done
)
mkdir -p testout
for run in 1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 16 17 18; do
    case $run in
        1) arms="rank rule edge circuit guard ledger2 join feed words packet vault bank drawer window folio stripe rowone";;
        2) arms=deferred;;
        3) arms=arch;;
        4) arms="slot slotall";;
        5) arms=plane;;
        6) arms="duet sleeve";;
        7) arms="ordinal relay";;
        8) arms="frames";;
        9) arms="descent descentcheck";;
        10) arms="quotient qcheck";;
        11) arms="inset region";;
        12) arms="ridge";;
        13) arms="shelf";;
        14) arms="catalog catcheck";;
        15) arms="pending pendingcheck";;
        16) arms="atlas atlascheck pointer";;
        17) arms="hinge weave shapecheck";;
        18) arms="berth separate adrift";;
    esac
    mkdir "testout/run-$run"
    bin/prove "testout/run-$run" bin/buster-wf-cc $(printf 'bin/%s ' $arms) >"tests/stress$run.tsv" 2>"tests/stress$run.logs"
done
```

[The recursive generator](lab/nested.c) adds C17 expressions containing direct and indirect calls, nested conditional operators, short circuits, array indices, casts, members, and unsigned arithmetic. Each case runs 17 generated functions over 13 states. It uses the two host compilers, the same comparison driver and ten experimental builds, including instrumented versions that check reconstruction of live operands and the incremental register mask. All 880 rows have equal objects between main and candidate and the same result from all three compilers. A row is a configuration of a test and an arm. The number of distinct generated source texts is 48. See [nested.tsv](tests/nested.tsv) and [nested2.tsv](tests/nested2.tsv).

```bash
mkdir -p testout/nested
bin/tree-check testout/nested bin/buster-wf-cc bin/frames bin/tally bin/circuit bin/stripe bin/packet bin/plane bin/ordinal bin/relay >tests/nested.tsv 2>tests/nested.log
mkdir -p testout/nested2
bin/tree-check testout/nested2 bin/buster-wf-cc bin/descent bin/descentcheck >tests/nested2.tsv 2>tests/nested2.log
```

[The short-name tests](lab/spelltest.c) force hundreds to thousands of distinct eight-character identifiers into the same physical bucket, vary prefixes from one to eight characters and alternate `#define`, `#undef`, ordinary references, aliases and `__LINE__`. There are [132 successful comparisons](tests/spell.tsv) over the production-shaped variant and a checked one that re-runs ordinary lookup for every predicted hit. Each row compares the emitted object with the unmodified reference at that tile cut and executes it against both host compilers.

```bash
mkdir -p testout/spell
bin/spell-check testout/spell bin/buster-wf-cc bin/quotient bin/qcheck >tests/spell.tsv 2>tests/spell.log
mkdir -p testout/late
bin/late-check testout/late bin/buster-wf-cc bin/catalog bin/catcheck bin/pending bin/pendingcheck >tests/late.tsv 2>tests/late.log
```

[The separate macro tests](lab/late.c) create clashes in the 2,048-entry name directory and its 1,024-entry alternative. They also vary replacement order, `defined`, undefinition, push and pop, nested stringization, line indirection, function-like redefinition and including the entire sequence through a header. A checked compiler queries the general dictionary before committing a proposed new spelling. In the first design it also verifies the committed lookup immediately. The delayed-record design must let the first later reference trigger publication. There are [264 successful comparisons](tests/late.tsv) with the two versions and their two check builds.

### Sanitizers and corpus equality

All sanitizer builds are for correctness only. The CLI's custom aligned 64-byte string read in `wf_cc_start.c` triggers ASan on **stock before compiling input**. For this check alone I kept the ordinary C runtime for memory and string functions in both arms. See [tests/asan-baseline.txt](tests/asan-baseline.txt). The five generated inputs at the middle size and a full 1,594-object batch exercised these configurations under ASan and UBSan with the label check. Leak detection was off. The sanitizer rows retain per-corpus digests [here](tests/sanitizers.tsv). The reproduced checks can be split into several smaller driver lists to limit memory. In particular, the ledger overlay is named `ledger`, even though the release binary was called `ledger2`.

```bash
export DEVINCLUDE=$(clang -print-resource-dir)/include
export EXTRA='-D__TIME__="12:34:56"' LIST=1
mkdir -p testout/dev-plane testout/stress
for suite in 'columns 72' 'guards 612' 'names 4099' 'growth 8371' 'phases 621'; do
    read -r item size <<<"$suite"
    file="$item.c"
    if test "$item" = growth; then file=growth.h; fi
    bin/challenges "$item" 20261226 "$size" >"testout/stress/$file"
done
printf '#include "growth.h"\n' > testout/stress/growth.c
# Development environment only. Resolve the resource directory and GUI headers.
sed '/t.args\[t.first++\] = corpus.flags.items\[k\];/{n;a\
    if (strcmp(corpus.kind->label,"musl1336")) { t.args[t.first++] = "-isystem"; t.args[t.first++]=getenv("DEVINCLUDE"); t.args[t.first++]=getenv("DEVC"); t.args[t.first++]=getenv("DEVF"); }
}' lab/sample.c >testout/devcheck.c
export DEVC="-I$S/gui/usr/include" DEVF="-I$S/gui/usr/include/freetype2"
clang -O2 -Ilab -I../buster/tools/wavefront testout/devcheck.c -lm -o bin/check
projects=sqlite3,shell,lua33,musl1336,ctest220,raddbg,radbin,lnk
bin/check batch "$projects" 0 0 testout/dev-plane bin/buster-wf-cc bin/plane bin/dispatch >tests/local 2>tests/local.distribution

mapfile -d '' -t zen < "$S/zen5"; cd "$S"; mkdir -p san; export ASAN_OPTIONS=detect_leaks=0:abort_on_error=1 UBSAN_OPTIONS=halt_on_error=1
sed '/^\/\/ The memory and string functions, /,$d' ../buster/tools/wavefront/wf_cc_start.c >san/wf_cc_start.c
for n in stock folio stripe guard ledger feed drawer packet circuit rank words window join edge rule bank vault deferred arch plane duet sleeve ordinal relay frames descent quotient inset region ridge shelf catalog pending atlas hinge weave berth; do
    src="$n"
    if test "$n" = stock; then src=../buster; fi
    cc="$src"/tools/wavefront/wf_cc.c
    if ! test -f "$cc"; then cc=../buster/tools/wavefront/wf_cc.c; fi
    cp "$cc" san/"$n".c
    cc=san/"$n".c
    clang "${zen[@]}" -gline-tables-only -O0 -fno-strict-aliasing -fsanitize=address,undefined -fno-omit-frame-pointer -DBUSTER_WF_CHECK_LABELS=1 -Wall -Wextra -Werror -fno-pie -no-pie -I"$src"/src -I../buster/src -I../buster/tools/wavefront -Ilab "$cc" -lm -o san/"$n"
    sha256sum san/"$n"
    for t in columns phases guards names growth;do
       san/"$n" -c -w testout/stress/$t.c -o san/"$n".o 2>tests/check-"$n"-"$t".log || { head -c1200 tests/check-"$n"-"$t".log;exit 1; }
    done
done
ulimit -s 65536
mkdir testout/sana
bin/check batch "$projects" 0 0 testout/sana bin/buster-wf-cc $(printf 'san/%s ' stock folio stripe guard ledger feed drawer packet circuit rank words window join edge rule bank vault deferred arch plane duet sleeve ordinal relay frames descent quotient inset region ridge shelf catalog pending atlas hinge weave berth) >tests/checked 2>tests/sanitizer.log
awk '$1=="files" { if ($4=="buster-wf-cc") r=$8; if ($8!=r) bad++ } END { exit bad!=0 }' tests/checked
unset EXTRA LIST
```

### When the primary file lies about its size

[The arena test](lab/ranges.c) generates four header depths and six file lengths. It uses 512 bytes with a line splice through `include`, then 16,383, 16,384, 65,535, 65,536 and 65,537 bytes. The splice is legal and defeats the driver's heuristic. Up to 60 distinct headers of just under 64 KiB must enter by ordinary reads. Other headers pass the file mapping threshold. This crosses private-data reservations, the tile exclusion interval and the initial huge page. The generator inserts up to 28,800 distinct long definition and structure names, removes and redefines macros, includes headers twice and reads fields in a different order. The largest case has 7,200 structures with eight fields. Lookups in other functions exercise the larger member directory and its saturation fallback. The output also depends on line and file changes.

The [24 outputs](tests/ranges.tsv) and dependency lists compare equal **528 times**, 11 release and 11 sanitizer arms. The reference object is executed for each test. GCC and Clang independently compile and run the four header depths with the 512-byte source. The [untimed census](tests/ranges.pages) records the source path and variant before the usual page fields. In `u60_512.c` the member state reaches 2,050 (saturated) and shelf's VFS reaches 7,816,418 bytes, safely beyond the reserved interval. **Local** minor faults at the observation point are 4,253 for stock, 5,853 for region and 5,862 for shelf. A size-class guess can backfire even where the resulting code is right. These counts come from the untimed checks. They do not enter any speed estimate. In particular there is no timing claim on generated inputs.

[Another 216 comparisons](tests/storage.tsv) cover static storage, its indirection control, the two overlaid scratch layouts and the checked and sanitizer variants. The [instrumented versions](tests/storage.pages) of the three designs and stock also matched. These tests exercise growth and relocation of the storage that survives a tile refill.

[A further 96 comparisons](tests/borrowed.tsv) repeat the same exercise for the borrowed arena, separate prebuffer, forced fallback and sanitizer build. The [paired instrumented checks](tests/borrowed.pages) include both the tiny and medium page layouts.

Run `timeout 180 bash lab/borrow-cli.sh` after the sanitizer builds. The [31 cases](tests/borrow-cli.tsv) compare seven ordinary variants and three sanitizer builds to main, including the status and the digests of stdout, stderr, manifest report, remaining objects and dependency files. Each destination initially contains stale data. The cases include stdin via `/dev/stdin`, rejection of a bare `-`, three lengths through a FIFO, empty and missing files, bad syntax, missing forced include, a directory read error, one, two and failing multi-entry manifests, and eighteen byte lengths straddling read, page and mapping boundaries. Source text at the end of the file uses `__FILE__`, a forced include, a definition and an undefinition. The script links and runs the reference main function after each successful nonempty case. The FIFO writer submits a continuous file. This does not check every possible pattern of interrupted or fragmented reads.

**A separate fragmented writer catches silent data loss on main.** See [#6517](https://github.com/buster14a/buster/issues/6517). Run `timeout 60 bash lab/check-fragments.sh` after the ordinary builds, with the two reference commits available in the sibling checkout. A [writer](lab/fragments.c) forces capacity to 4,096 bytes and supplies two pages with a different function on each. [The original and seven layout variants](tests/fragments.tsv) exit successfully but omit the second function on the FIFO. The writer may finish or see a broken pipe. Both functions appear for a regular file. [A second comparison](tests/latest-fragments.tsv) reproduces the failure at 4c8614574ffbb68406847cc30f30af8c9c2927c1. GCC, Clang and two experimental read loops ([drain](patches/drain.diff) and [tidal](patches/tidal.diff) over the borrowed arena) retain both functions. Each loop retries EINTR and requires EOF or a full prefix. These two fixes were checked against all 1,594 regular-file objects in both launch modes. They have no timing claim. Budget a possible extra read per short file when evaluating any implementation.

```bash
set -euo pipefail
export ASAN_OPTIONS=detect_leaks=0:abort_on_error=1 UBSAN_OPTIONS=halt_on_error=1
ulimit -s 65536
mkdir -p testout/ranges
(
    cd testout/ranges
    ../../bin/ranges
    printf 'source\tobject_B\tobject_sha256\tdeps_sha256\tmatched\n' >../../tests/ranges.tsv
    : >../../tests/ranges.pages
    arms=(bin/{drawer,folio,window,arch,duet,sleeve,inset,region,ridge,shelf,relay})
    arms+=(san/{drawer,folio,window,arch,duet,sleeve,inset,region,ridge,shelf,relay})
    for f in u{1,6,26,60}_{512,16383,16384,65535,65536,65537}.c; do
        options=(-w -c "$f" -o unit.o -MD -MF unit.d)
        ../../bin/buster-wf-cc "${options[@]}"
        mv unit.o reference.o
        mv unit.d reference.d
        gcc -no-pie reference.o -o test
        ./test
        if [[ $f == *_512.c ]]; then
            for cc in gcc clang; do
                "$cc" -w -O0 "$f" -o oracle
                ./oracle
            done
        fi
        for arm in "${arms[@]}"; do
            echo "$f $arm"
            "../../$arm" "${options[@]}"
            cmp reference.o unit.o
            cmp reference.d unit.d
            mv unit.o last.o
            mv unit.d last.d
        done
        for arm in mcstock mcregion mcshelf; do
            "../../bin/$arm" "${options[@]}" 2>pages
            cmp reference.o unit.o
            cmp reference.d unit.d
            printf '%s\t%s\t' "$f" "$arm" >>../../tests/ranges.pages
            cat pages >>../../tests/ranges.pages
        done
        printf '%s\t%s\t%s\t%s\t%s\n' "$f" "$(stat -c%s reference.o)" "$(sha256sum reference.o | cut -d' ' -f1)" "$(sha256sum reference.d | cut -d' ' -f1)" "${#arms[@]}" >>../../tests/ranges.tsv
    done
)
set -euo pipefail
export ASAN_OPTIONS=detect_leaks=0:abort_on_error=1 UBSAN_OPTIONS=halt_on_error=1
ulimit -s 65536
mkdir -p testout/extra-ranges
(
    cd testout/extra-ranges
    ../../bin/ranges
    printf 'source\tobject_B\tobject_sha256\tdeps_sha256\tmatched\n' >../../tests/storage.tsv
    : >../../tests/storage.pages
    arms=(bin/{atlas,atlascheck,pointer,hinge,weave,shapecheck})
    arms+=(san/{atlas,hinge,weave})
    for f in u{1,6,26,60}_{512,16383,16384,65535,65536,65537}.c; do
        options=(-w -c "$f" -o unit.o -MD -MF unit.d)
        ../../bin/buster-wf-cc "${options[@]}"
        mv unit.o reference.o
        mv unit.d reference.d
        gcc -no-pie reference.o -o test
        ./test
        if [[ $f == *_512.c ]]; then
            for cc in gcc clang; do
                "$cc" -w -O0 "$f" -o oracle
                ./oracle
            done
        fi
        for arm in "${arms[@]}"; do
            echo "$f $arm"
            "../../$arm" "${options[@]}"
            cmp reference.o unit.o
            cmp reference.d unit.d
            mv unit.o last.o
            mv unit.d last.d
        done
        for arm in mcstock mcatlas mchinge mcweave; do
            "../../bin/$arm" "${options[@]}" 2>pages
            cmp reference.o unit.o
            cmp reference.d unit.d
            printf '%s\t%s\t' "$f" "$arm" >>../../tests/storage.pages
            cat pages >>../../tests/storage.pages
        done
        printf '%s\t%s\t%s\t%s\t%s\n' "$f" "$(stat -c%s reference.o)" "$(sha256sum reference.o | cut -d' ' -f1)" "$(sha256sum reference.d | cut -d' ' -f1)" "${#arms[@]}" >>../../tests/storage.tsv
    done
)
set -euo pipefail
export ASAN_OPTIONS=detect_leaks=0:abort_on_error=1 UBSAN_OPTIONS=halt_on_error=1
ulimit -s 65536
mkdir -p testout/unit-ranges
(
    cd testout/unit-ranges
    ../../bin/ranges
    printf 'source\tobject_B\tobject_sha256\tdeps_sha256\tmatched\n' >../../tests/borrowed.tsv
    : >../../tests/borrowed.pages
    arms=(bin/{berth,separate,adrift})
    arms+=(san/berth)
    for f in u{1,6,26,60}_{512,16383,16384,65535,65536,65537}.c; do
        options=(-w -c "$f" -o unit.o -MD -MF unit.d)
        ../../bin/buster-wf-cc "${options[@]}"
        mv unit.o reference.o
        mv unit.d reference.d
        gcc -no-pie reference.o -o test
        ./test
        if [[ $f == *_512.c ]]; then
            for cc in gcc clang; do
                "$cc" -w -O0 "$f" -o oracle
                ./oracle
            done
        fi
        for arm in "${arms[@]}"; do
            echo "$f $arm"
            "../../$arm" "${options[@]}"
            cmp reference.o unit.o
            cmp reference.d unit.d
            mv unit.o last.o
            mv unit.d last.d
        done
        for arm in mcstock mcberth; do
            "../../bin/$arm" "${options[@]}" 2>pages
            cmp reference.o unit.o
            cmp reference.d unit.d
            printf '%s\t%s\t' "$f" "$arm" >>../../tests/borrowed.pages
            cat pages >>../../tests/borrowed.pages
        done
        printf '%s\t%s\t%s\t%s\t%s\n' "$f" "$(stat -c%s reference.o)" "$(sha256sum reference.o | cut -d' ' -f1)" "$(sha256sum reference.d | cut -d' ' -f1)" "${#arms[@]}" >>../../tests/borrowed.tsv
    done
)
```

### Independent target checks

I ran the repository's `wf_objcheck` with LLVM disassembly on the common output set. The actual last writer in this local check was `dispatch`, the instrumented operator table. All three builds in the local command agreed on the SHA-256 digest for every corpus. See [object verdicts](tests/objects.jsonl) and the [summary](tests/objcheck.log). Of 11,939 functions, the checker followed 11,938 through their control flow. It did not follow musl's indirect jump in `__unmapself`. All 1,594 objects passed the structural rules. The 220 c-testsuite objects were linked individually and run with empty stdin. Every stdout matched its own pinned expected file, and every program exited successfully. See [tests/ctest.tsv](tests/ctest.tsv).

```bash
cd "$B"
clang -std=c17 -O2 -march=x86-64-v3 -maes -Isrc -fno-strict-aliasing -Wall -Wextra -Werror -Wno-unused-function tools/wavefront/wf_objcheck.c -o "$S/bin/wf_objcheck"
cd "$S"
find testout/dev-plane -type f -name '*.o' |LC_ALL=C sort > testout/list.txt
test "$(wc -l <testout/list.txt)" -eq 1594
bin/wf_objcheck --producer bin/dispatch --mode batch-0C --jobs 1 --record testout/objects.tsv @testout/list.txt >tests/objcheck.log 2>&1 || { tail -12 tests/objcheck.log; exit 1; }
tail -8 tests/objcheck.log;wc -l testout/objects.tsv;sha256sum testout/objects.tsv
```

```bash
cd "$S"
mkdir -p testout/runtime/ctest
printf "project\tsize\texit\tstdout\n" >tests/ctest.tsv
for file in testout/dev-plane/ctest220/*.o; do
    tag=$(basename "$file" .o)
    path=testout/runtime/ctest/"$tag"
    cc -no-pie "$file" -o "$path" -lm
    timeout 15 "$path" </dev/null > "$path.out"
    cmp "$path.out" "inputs/c-testsuite/tests/single-exec/$tag.c.expected"
    printf "%s\t%s\t0\t%s\n" "$tag" "$(wc -c <"$path.out")" "$(sha256sum "$path.out"|cut -d' ' -f1)" >>tests/ctest.tsv
done
test "$(wc -l <tests/ctest.tsv)" -eq 221
```

[lab/runtime.c](lab/runtime.c) links separately compiled GCC and Clang callers with the emitted SQLite, Lua and musl objects. These check 2,048 SQLite calls through a registered C function with transactions, a Lua coroutine and number exchange, and four math functions over 1,801 values each. The shell's own translation unit expects loadable extensions which the suite disables in the core. The shell smoke test therefore uses an extension-enabled system-compiled core. The callback test above uses the measured core.

The Wavefront-built linker emitted an x86-64 PE executable containing the six-byte entry function from a Clang COFF object. I used the two Wavefront-built RAD programs as command-line tools. They agreed byte for byte dumping a nonempty debug database converted from DWARF 4. In the original directory the dumps were 24,642 bytes each. A new path can change their contents. This checks execution and interoperability across the same inputs. It does not exercise the GUI. Set `TEST_CPU` to an available local CPU for this untimed check, here 1.

```bash
cd "$S"; obj=testout/dev-plane
for cc in gcc clang; do 
    "$cc" -std=c17 -O2 -Wall -Wextra -Werror -fno-builtin -no-pie -Iinputs/corpus/sqlite -Iinputs/lua/src lab/runtime.c "$obj"/sqlite3/sqlite3.o $(find "$obj"/lua33 -name '*.o' ! -name lua.o |LC_ALL=C sort) "$obj"/musl1336/{hypot,round,scalbn,frexp}.o -lm -ldl -lpthread -o testout/runtime/abi-"$cc"
    timeout 18 testout/runtime/abi-"$cc" >tests/abi-"$cc".log
    cat tests/abi-"$cc".log
done
cmp tests/abi-gcc.log tests/abi-clang.log
cd "$S"
mkdir -p testout/runtime/home
cc -O0 -c inputs/corpus/sqlite/sqlite3.c -o testout/runtime/sqlcore.o
cc -no-pie testout/dev-plane/shell/shell.o testout/runtime/sqlcore.o -o testout/runtime/sqlsh -lm -ldl -lpthread
testout/runtime/sqlsh -batch :memory: 'select sqlite_version(), 6 * 7;'
cc -no-pie testout/dev-plane/radbin/radbin_main.o -o testout/runtime/radbin -lm -ldl -lpthread
cd "$S"; cc -no-pie testout/dev-plane/lnk/lnk.o inputs/raddebugger/src/third_party/blake3/blake3_*unix.S -o testout/runtime/lnk -lm -ldl -lpthread
cc -no-pie testout/dev-plane/raddbg/raddbg_main.o -o testout/runtime/raddbg -lm -ldl -lpthread -l:libX11.so.6 -l:libXext.so.6 -l:libXrandr.so.2 -l:libfreetype.so.6 -l:libGL.so.1 -l:libXfixes.so.3 -l:libEGL.so.1
cd "$S"/testout/runtime/home; ulimit -c 0; export HOME=$PWD; unset DISPLAY WAYLAND_DISPLAY
printf '%s\n' 'int entry(void) { return 7; }' > entry.c
clang --target=x86_64-pc-windows-msvc -O0 -c entry.c -o entry.obj
timeout 15 taskset -c "$TEST_CPU" ../lnk /rad_workers:1 /machine:x64 /entry:entry /subsystem:console /nodefaultlib /out:entry.exe entry.obj >lnk.cmd 2>&1 || { cat lnk.cmd|head -14;exit 1; }
file entry.exe; objdump -h entry.exe|head -14
timeout 15 taskset -c "$TEST_CPU" ../radbin --dump entry.exe > dump.exe 2>dump.err || { head dump.err;exit 2; }
head -10 dump.exe|cut -c1-144; head dump.err
timeout 15 taskset -c "$TEST_CPU" ../raddbg --bin --dump entry.exe > integrated.exe 2>integrated.err || { head integrated.err;exit 3; }
head -10 integrated.exe|cut -c1-144; head integrated.err; wc -c dump.exe integrated.exe
sha256sum dump.exe integrated.exe
cd "$S"/testout/runtime/home; ulimit -c 0; export HOME=$PWD; unset DISPLAY WAYLAND_DISPLAY
cat > tree.c <<'TREE'
struct cell {int value; struct cell *next;};
static int sum(struct cell *p)
{
    int n = 0;
    while (p) { n += p->value; p = p->next; }
    return n;
}
int main(void)
{
    struct cell a = {37, 0}, b={5, &a};
    return sum(&b) != 42;
}
TREE
cc -gdwarf-4 -O0 -no-pie tree.c -o tree && ./tree
timeout 15 taskset -c "$TEST_CPU" ../radbin --rdi --deterministic --out:tree.rdi tree >make.out 2>make.err || { head make.err; exit 1; }
ls -l tree.rdi; head make.err
timeout 15 taskset -c "$TEST_CPU" ../radbin --dump tree.rdi >from-radbin 2>from-radbin.err || { head from-radbin.err;exit 2; }
timeout 15 taskset -c "$TEST_CPU" ../raddbg --bin --dump tree.rdi >from-raddbg 2>from-raddbg.err || { head from-raddbg.err;exit 3; }
head -4 from-radbin|cut -c1-144; head from-radbin.err; wc -c from-radbin from-raddbg
sha256sum from-radbin from-raddbg
grep -m4 -E 'tree.c|sum|cell' from-radbin|cut -c1-128
cmp from-radbin from-raddbg
```

[lab/recode.c](lab/recode.c) compares the unmodified finalizer with table words and physical packets on 1,032,064 operation records in 784 groups. The stream includes 242 late null tests. Packet sealed 512,407 records. All three produce digest `23a82255007a7956deca88070285e73998e73480c19f67de05ed452e4ff1ba14`. This probes field encodings, fixups and byte equality. It is not a performance workload.

```bash
mkdir -p testout/recode
for arm in base packet words; do
    clang "${zen[@]}" -O2 -Wall -Wextra -Werror -fno-strict-aliasing -Wno-unused-function -I"$arm/src" -I../buster/src -Ilab lab/recode.c -o "bin/rec-$arm"
    "bin/rec-$arm" >"testout/recode/$arm.bin" 2>"tests/recode-$arm.log"
    cmp testout/recode/base.bin "testout/recode/$arm.bin"
    sha256sum "testout/recode/$arm.bin"
done
```

## Negative results matter

* The first direct token feed, before the carry change in [patches/carry.diff](patches/carry.diff), exposed eleven tile failures in the value checks. Varying the cut reproduced the underlying old-style function declarator problem on main. See [#6486](https://github.com/buster14a/buster/issues/6486) and [the failing log](tests/feed0-values.log). The measured overlay includes a narrow accommodation for a parenthesized declarator. It passes the tested cuts, but the general declarator continuation problem needs its own fix. The feed has no claim to a proven C-equivalent rewrite.
* Reusing the punctuation payload for transition codes passed object checks and the six groups. It silently erased the source line on a failing declaration. The [baseline](tests/diagnostic.buster-wf-cc) and [separate column](tests/diagnostic.plane) report line 102. The [destructive form](tests/diagnostic.slotall) loses it. That design is rejected even if its timings might have been favorable. The [guarded form](tests/diagnostic.slot) keeps the payload but has virtually no reach.

```bash
cd "$S"
clang -O2 lab/boundary.c -o bin/boundary
bin/boundary >testout/boundary.c
for i in {0..100}; do echo 'int n;'; done >testout/bad.c
echo 'int broken = ;' >>testout/bad.c
for cc in buster-wf-cc slot slotall plane; do
    bin/"$cc" -c -w testout/bad.c -o testout/bad.o 2>"tests/diagnostic.$cc" && exit 1
done
```
