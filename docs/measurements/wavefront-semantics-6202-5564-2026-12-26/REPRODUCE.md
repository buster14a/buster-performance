# Reproduce the front-end audit

The source revision is [buster c107157f8182e09d4709a30cc589d6bdbf39ff30](https://github.com/buster14a/buster/tree/c107157f8182e09d4709a30cc589d6bdbf39ff30).
These are Bash command transcripts for a clean Linux x86-64 checkout of that revision, with
`buster-performance` beside it. Set `E` to this directory if it is elsewhere. Run from buster's root
and keep `R`, `S` and `E` across sections. The inputs are original tiny programs. Inspect a new `run`
row before adding it. The runner links and executes those rows only. Run locally in a disposable build area.

## Release drivers and one case

Here `clang` is 23.1.4 (LLVM `7a941dfb2877a0b8cf30323fefa85ad019e0b0f5`), `gcc` is Debian
14.2.0-19, `clang-22`, `llvm-profdata-22` and `llvm-cov-22` are Debian 22.1.8. The coverage build
is the only step that needs LLVM 22. The project [build and driver guide](https://github.com/buster14a/buster/blob/c107157f8182e09d4709a30cc589d6bdbf39ff30/docs/commands/wavefront.md)
describes the pinned toolchain and machine requirements. We used the vector host flags and
the driver's own flags, including its link options. [Build hashes](receipts/drivers.sha256) document
these specific outputs. Linker, system libraries and build paths can change the hashes.

```bash
set -euo pipefail
export LC_ALL=C
R=$PWD
E=$(realpath ../buster-performance/docs/measurements/wavefront-semantics-6202-5564-2026-12-26)
S=$(mktemp -d)
mkdir -p build/pinned
mapfile -d '' -t arch < <(BUSTER_HOST_ARCH=vector ./build.sh print-host-flags)
test "${#arch[@]}" -ge 5
for row in "buster-wf-cc wf_cc" "buster-wf-opt wf_opt_cc" "buster-wf wf_driver"; do
    read -r driver source <<< "$row"
    read -r -a opts <<<"$(awk -v d="$driver" '$1==d&&$2=="compile"{$1=$2="";print}' tools/wavefront/drivers.flags)"
    read -r -a link <<<"$(awk -v d="$driver" '$1==d&&$2=="link"{$1=$2="";print}' tools/wavefront/drivers.flags)"
    clang "${arch[@]}" "${opts[@]}" -Isrc "tools/wavefront/$source.c" -o "build/pinned/$driver" "${link[@]}"
done
clang -O2 -Wall -Wextra -Werror tools/wavefront/wf_gates.c -o build/pinned/wf_gates
clang -std=c17 -O2 -Wall -Wextra -Werror "$E/audit.c" -o build/audit

build/audit "$E/values.tsv" build/pinned/buster-wf-cc build/pinned/buster-wf-opt clang gcc fn-open-true
build/audit "$E/calls.tsv"  build/pinned/buster-wf-cc build/pinned/buster-wf-opt clang gcc varargs-direct
```

Each input is a six-field TSV with a comment header. Fields are family, ID, C17 paragraph, kind,
one complete translation unit and either its valid mate or its expected process exit status.
For example, `awk -F'\t' '$2=="varargs-direct"{print $5}' "$E/calls.tsv"` extracts the invalid
unit and field 6 is its control. A complaint about a different construct, or an IR error, can
satisfy this coarse count and still fail an acceptance test.

[The runner](audit.c) issues `DRIVER -std=c17 LEVEL -c u.c -o u.o -MD -MF u.d` with the following
variations. It pre-seeds the object and dependencies separately. For successful builds it looks for
a new ELF header and a dependency rule targeting the new object. For refusal it records both
files' state. Both standard streams are captured together. The log field prefers an error over a warning
over other text. Directory prefixes are removed. A negative status is a signal. Each child has a 10 s alarm.

| Name | Additional settings |
| --- | --- |
| `cc`, `opt` | Release 0C at `-O0` and optimizer at `-O2` |
| `verify`, `strict` | `-O2 --opt-verify` or `-O2 --opt-strict` separately. Strict disables fallback. It is unrelated to C dialect selection. |
| `o1`, `o3` | `-O1` and `-O3` for runnable cases |
| `clang`, `gcc`, `clang2`, `gcc2` | `-O0` or `-O2` with `-pedantic-errors`. Clang also gets `-Wno-error=strict-prototypes -Wno-error=deprecated-non-prototype`, since C17 still allows non-prototype declarations. |
| `ubsan` | Same Clang flags at `-O1 -fsanitize=undefined -fno-sanitize-recover=all` |
| `gnu-*` | Diagnostic pairs only, `-std=gnu17` without pedantic flags, both references at `-O0` and both production levels |
| `ped-cc`, `ped-opt` | Diagnostic pairs only, `-std=c17 -pedantic` |

For programs the link is `clang -no-pie u.o -o app -lm`, adding `-fsanitize=undefined` for UBSan.
Each program runs twice. The cases avoid I/O. Only the first execution's output is inspected for
sanitizer text. The runner is a recorder. A zero exit from the runner means recording finished.
Use the result columns to judge the compiler.

## Regenerate and verify the tables

[contexts.c](contexts.c), [records.c](records.c) and [generic.c](generic.c) generate the three
named crosses. The remaining cases are hand-written. Use the same compiler versions and locale to
reproduce the reference message text. If versions differ, compare exit classes, messages and output
state by ID. The last part checks the **recorded** evidence and regenerates [summary.tsv](summary.tsv).
To test a change, omit the raw `cmp` and compare each repaired class with its controls.
[readout.c](readout.c) checks the relationships of this baseline, including the two reference exceptions
and whether an alleged failure has a dissenting reference.

```bash
set -eu
for impl in clang gcc; do
    for name in audit contexts records generic; do
        "$impl" -std=c17 -O2 -Wall -Wextra -Werror "$E/$name.c" -o "build/$name"
        if test "$name" != audit; then
            "build/$name" >"$S/$name-$impl.tsv"
            cmp "$S/$name-$impl.tsv" "$E/$name.tsv"
        fi
    done
done
clang -std=c17 -O2 -Wall -Wextra -Werror "$E/audit.c" -o build/audit
set -eu
mkdir -p "$S/results"
for name in place calls control declarations contexts records generic demand profile run values visibility forms; do
    build/audit "$E/$name.tsv" build/pinned/buster-wf-cc build/pinned/buster-wf-opt clang gcc > "$S/results/$name.tsv"
    cmp "$S/results/$name.tsv" "$E/results/$name.tsv"
done
set -eu
for impl in clang gcc; do
    "$impl" -std=c17 -O2 -Wall -Wextra -Werror "$E/readout.c" -o build/readout
    cat "$E"/results/{place,calls,control,declarations,contexts,records,generic,demand,profile,run,values,visibility,forms}.tsv | build/readout >"$S/readout-$impl.tsv"
done
cmp "$S/readout-clang.tsv" "$S/readout-gcc.tsv"
cmp "$S/readout-clang.tsv" "$E/summary.tsv"
```

## Existing repository tests

The pinned Clang resource directory was outside the driver's system search path here. Three diagnostic
fixtures had missing-header failures without it. [include.c](include.c) prepends only `-isystem DIR` by
`execv` for those three. The two sema matrices, names and the new individual cases used the drivers directly.
[Receipts](receipts) preserve the successful runs, including known failures, the seeded sema self-test and
location misses. The installed directory line is elided.

```bash
set -eu
G=build/pinned/wf_gates
CC=build/pinned/buster-wf-cc
OPT=build/pinned/buster-wf-opt
"$G" --fixture sema "$CC" clang
"$G" --fixture sema "$OPT" clang -O2
"$G" --fixture names "$CC" clang "$OPT"
inc="$(clang -print-resource-dir)/include"
for d in cc opt; do
    clang -std=c17 -O2 -Wall -Wextra -Werror -DDRIVER="\"$R/build/pinned/buster-wf-$d\"" \
        -DRESOURCE="\"$inc\"" "$E/include.c" -o "build/header-$d"
done
"$G" --fixture required build/header-cc clang
"$G" --fixture diag build/header-cc clang
"$G" --fixture errors build/header-cc clang build/header-opt
```

## Assembly and delayed layout

The disassemblies isolate the final argument register and element step. They strip trailing whitespace.
Use GNU binutils for matching text.

```bash
set -eu
mkdir -p "$S/asm"
for id in fn-open-true fn-open-reverse npc-step; do
    awk -F'\t' -v id="$id" '$2==id {print $5}' "$E"/{run,values}.tsv > "$S/asm/$id.c"
    for driver in cc opt; do
        level=-O0; if test "$driver" = opt; then level=-O2; fi
        obj="$S/asm/$id-$driver.o"
        "build/pinned/buster-wf-$driver" -std=c17 "$level" -c "$S/asm/$id.c" -o "$obj"
        (cd "$S/asm"; objdump -drwC -Mintel "$id-$driver.o" | sed -e 's/[[:space:]]*$//') > "$S/asm/$id-$driver.asm"
        cmp "$S/asm/$id-$driver.asm" "$E/asm/$id-$driver.asm"
    done
done
```

Each layout variant is a separate executable. All four include the same header. `early` forces the record
before the completion, `late` after it, `same` after a five-element completion and `other` after a seven-element
one. Compare the size of symbol `s` with the program's `sizeof s.c`. Hashes compare **one variant and
driver** across execution arrangements. [The pool reported](receipts/layout.txt) three restores with two
sticky resets on each 0C batch where enabled. B1 capture turns the pool off. These small units test the
three settings and replay. They do not force a tile boundary within a declaration.

```bash
(
set -eu
mkdir -p "$S/layout"
cd "$S/layout"
cat >base.h <<'END'
extern int a[];
struct S { char c[_Generic(&a, int (*)[5]: 1, default: 2)]; };
END
for variant in early late same other; do
    out="$variant.c"
    echo '#include "base.h"' >"$out"
    case "$variant" in
      early) echo 'struct S s; int a[3];' >>"$out";;
      late) echo 'int a[3]; struct S s;' >>"$out";;
      same) echo 'int a[5]; struct S s;' >>"$out";;
      other) echo 'int a[7]; struct S s;' >>"$out";;
    esac
    echo 'int main(void) { return sizeof s.c; }' >>"$out"
done
printf 'driver\ttile\tbatch\tvariant\tobject_size\texit1\texit2\tobject_sha256\n' > table.tsv
for d in clang gcc cc opt; do
    levels=(default)
    modes=(single)
    case "$d" in
      clang|gcc) prog=$d; flags=(-std=c17 -O2 -pedantic-errors -c);;
      cc|opt) prog="$R/build/pinned/buster-wf-$d"; flags=(-std=c17 -O0 -c)
          if test "$d" = opt; then flags=(-std=c17 -O2 -c); fi
          levels=(4096 24576 49152); modes=(single forward reverse nopool);;
    esac
    for tile in "${levels[@]}"; do
        options=("${flags[@]}")
        if test "$tile" != default; then options+=(--tile-target "$tile"); fi
        for mode in "${modes[@]}"; do
            case "$mode" in
              single) for unit in early late same other; do "$prog" "${options[@]}" "$unit.c"; done;;
              forward) "$prog" "${options[@]}" --preamble-stats early.c late.c same.c other.c 2>"$d.$tile.$mode.log";;
              reverse) "$prog" "${options[@]}" --preamble-stats other.c same.c late.c early.c 2>"$d.$tile.$mode.log";;
              nopool) "$prog" "${options[@]}" --no-preamble-pool early.c late.c same.c other.c;;
            esac
            for unit in early late same other; do
                obj=$unit.o
                clang -no-pie "$obj" -o ./app
                a=0; ./app || a=$?
                b=0; ./app || b=$?
                printf '%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s\n' "$d" "$tile" "$mode" "$unit" "$(readelf -Ws "$obj" | awk '$NF=="s"{print $3}')" "$a" "$b" "$(sha256sum "$obj" | cut -d' ' -f1)" >> table.tsv
            done
        done
    done
done
cmp table.tsv "$E/layout.tsv"
)
```

## Count candidate sites on the eight corpora

These probes answer questions of frequency. Do not time them. They run in scratch trees.
[corpus.c](corpus.c) uses the engine's own `wf_corpora.h`, including input checks, flags, build directory
and unit order. We used the [Debian headers listed here](receipts/headers.tsv), the pinned resource
directory and native x86-64 system headers. The RAD builds need the graphics headers. Our APT download
used the environment's Debian mirror and extracted the packages under `S`. No host files need changing.
Install paths and system header revisions may affect object hashes or counts. Both sides of an object
comparison must use the same paths and inputs. The wrapper fixes `__TIME__` and `__DATE__` to remove
an incidental variation between the builds.

```bash
set -eu
mkdir -p "$S/gui" "$S/debs"
(
    cd "$S/debs"
    apt-get download libfreetype-dev libx11-dev libxext-dev libxfixes-dev libxrandr-dev libgl-dev \
        libegl-dev libglx-dev libxrender-dev x11proto-dev libxau-dev libxdmcp-dev libxcb1-dev \
        libpng-dev libglvnd-core-dev
    for f in *.deb; do dpkg-deb -x "$f" "$S/gui"; done
)
clang -std=c17 -O2 -Wall -Wextra -Werror -fno-strict-aliasing tools/ci/fetch-pinned.c -o build/fetch-pinned
build/fetch-pinned wavefront "$S/inputs"
clang -std=c17 -O2 -Wall -Wextra -Werror -Itools/wavefront "$E/corpus.c" -o build/corpus
```

### Function and line visits

We added a call after each TU to read the terminal state using [saved.h](saved.h) and returned via the
runtime to flush coverage. Line numbers below are for the pinned revision only. Coverage uses the
standard entry point. Production uses the project's entry and driver flags. [profile.c](profile.c) checks
each log's unit count and the diff result, then reads FNDA entries or specific DA lines in the coverage
export. It rejects duplicate counter keys. A dash means no such counter in that export. `expanded_0C`
and `body_0C` in both rows are from the census-capable 0C driver on the same input. A summation over
both drivers would count the denominator twice.

```bash
set -eu
mkdir -p "$S/probe"
mapfile -d '' -t arch < <(BUSTER_HOST_ARCH=vector ./build.sh print-host-flags)
for name in wf_cc wf_opt_cc; do
    if test "$name" = wf_cc; then
        sed -e '197a\            audit_saved(e, src_path);' -e '569a\                        audit_saved(\&eng, in_files[fi]);' tools/wavefront/wf_cc.c
    else
        sed -e '365a\                    audit_saved(\&eng, in_files[fi]);' tools/wavefront/wf_opt_cc.c
    fi | sed -e '/^static WfEngine eng;/a\#include "saved.h"' -e 's/_exit(0);/return 0;/' > "$S/probe/$name.c"
    clang-22 "${arch[@]}" -O1 -fno-strict-aliasing -fsigned-char -ffp-contract=off -fprofile-instr-generate -fcoverage-mapping -fno-pie -no-pie -Isrc -Itools/wavefront -I"$E" "$S/probe/$name.c" -o "$S/probe/$name" > "$S/probe/$name.log" 2>&1
done
set -eu
inc="$(clang -print-resource-dir)/include"
for driver in wf_cc wf_opt_cc; do
    level=-O0; prod=buster-wf-cc
    if test "$driver" = wf_opt_cc; then level=-O2; prod=buster-wf-opt; fi
    for unit in sqlite3 shell lua33 musl1336 ctest220 raddbg radbin lnk; do
        out="$S/probe/$driver-$unit"
        mkdir -p "$out"/{counted,release}
        opts=("$S/inputs" "$inc" "$S/gui/usr/include" "$unit")
        (cd "$out/release"; "$R/build/corpus" "${opts[@]}" "$R/build/pinned/$prod" "$level") >"$out/release.log" 2>&1 || { tail -4 "$out/release.log"; exit 1; }
        (cd "$out/counted"; LLVM_PROFILE_FILE="$out/counts.profraw" "$R/build/corpus" "${opts[@]}" "$S/probe/$driver" "$level") >"$out/counted.log" 2>&1 || { tail -4 "$out/counted.log"; exit 1; }
        diff -qr "$out/counted" "$out/release" > "$out/diff.log" || { head -3 "$out/diff.log"; exit 1; }
        llvm-profdata-22 merge -sparse "$out/counts.profraw" -o "$out/counts.profdata"

        llvm-cov-22 export "$S/probe/$driver" -instr-profile="$out/counts.profdata" -format=lcov -skip-branches src/buster/compiler/c_wavefront_{lower,walk_expr,walk_body,c17_cold,type,decl_phrase,opt_b1_common,opt_b1_sink,opt_codegen,opt_b1_c17}.c > "$out/lcov" 2> "$out/notes"

    done
done
set -eu
inc="$(clang -print-resource-dir)/include"
for unit in sqlite3 shell lua33 musl1336 ctest220 raddbg radbin lnk; do
    out="$S/probe/wf_cc-$unit"
    mkdir -p "$out/census"
    (cd "$out/census"; "$R/build/corpus" "$S/inputs" "$inc" "$S/gui/usr/include" "$unit" "$R/build/pinned/buster-wf" -O0 --census --census-json "$out/census.json" --census-skip-tsv "$out/skip.tsv" --no-write) >"$out/census.log" 2>&1 || { tail -7 "$out/census.log"; exit 1; }

done
set -eu
mkdir -p "$S/focused"
for id in varargs-direct varargs-two indirect-zero parenthesized non-fn-object direct-zero adjust-parameter const-local rvalue-sum const-deref const-member const-pointer addr-register array-object dot-pointer arrow-record distance assign-deep assign-void if-void switch-float switch-default case-outside join.cond generic-no-match generic-key-tag record-then-array record-force-array fn-open-true npc-step; do
    awk -F'\t' -v id="$id" '$2==id {print $5}' "$E"/{place,calls,control,contexts,demand,visibility,values,run}.tsv > "$S/focused/u.c"
    test "$(wc -l < "$S/focused/u.c")" -eq 1
    for driver in wf_cc wf_opt_cc; do
        level=-O0; if test "$driver" = wf_opt_cc; then level=-O2; fi
        out="$S/focused/$driver-$id"
        LLVM_PROFILE_FILE="$out.profraw" "$S/probe/$driver" "$level" -std=c17 -c "$S/focused/u.c" -o "$out.o" > "$out.log" 2>&1 || test "$?" -eq 1
        if test -f "$out.profraw"; then
            llvm-profdata-22 merge -sparse "$out.profraw" -o "$out.p"
            llvm-cov-22 export "$S/probe/$driver" -instr-profile="$out.p" -format=lcov -skip-branches src/buster/compiler/c_wavefront_{lower,walk_expr,walk_body,c17_cold,type,decl_phrase,opt_b1_common,opt_b1_sink,opt_codegen,opt_b1_c17}.c > "$out.lcov"
        else echo "no counter $driver $id"; exit 1; fi
    done
done
for impl in clang gcc; do
    "$impl" -std=c17 -O2 -Wall -Wextra -Werror "$E/profile.c" -o build/profile
    build/profile "$S/probe" > "$S/events-$impl.tsv"
    build/profile "$S/focused" varargs-direct varargs-two indirect-zero parenthesized non-fn-object direct-zero adjust-parameter const-local rvalue-sum const-deref const-member const-pointer addr-register array-object dot-pointer arrow-record distance assign-deep assign-void if-void switch-float switch-default case-outside join.cond generic-no-match generic-key-tag record-then-array record-force-array fn-open-true npc-step > "$S/focused-$impl.tsv"
done
for name in events focused; do cmp "$S/$name-clang.tsv" "$S/$name-gcc.tsv" && cmp "$S/$name-clang.tsv" "$E/$name.tsv"; done
```

### Packed type words and prior bindings

A second build instruments a clean scratch copy of the source tree. The following code
partitions the visits. Use a fresh `S/shapes`. The arrays live outside the engine. A `cc-*` row under
`wf_opt_cc` is the 0C walk running in that process. The count of assignments accepted by the inline
path is a subset of `cc-assign`. The statement shortcut is a separate path. `b1-stmt` counts successful
short `x = y;` or `x = integer;` cases at one exit of `wf_sink_try_fast_assign`.
`b1-ternary` runs after array decay. `cc-ternary` is at entry to the reduction.
[shapes.h](shapes.h) uses exactly five buckets. For pairs it counts both words below 8, both with
pointer bits and equal words, both with pointer bits and unequal words, one with pointer bits and
everything else. For `bind` the first two count zero and nonzero previous bindings. Treat the partitions
as cost clues. Equality of packed words never certifies full C compatibility.

```bash
set -eu
mkdir -p "$S/shapes"
cp -R src "$S/shapes/"
dir="$S/shapes/src/buster/compiler"
sed -i -e '462a\                        if (tok == WF_TOK_ASSIGN) shape_pair(B1_ASSIGN, lv.wf_ty, vtop.wf_ty);' \
   -e '476a\                            shape_pair(CC_ASSIGN, lv_ty, rv_ty);' \
   -e '488a\                                shape_pair(CC_INLINE_ASSIGN, lv_ty, rv_ty);' \
   -e '543a\                            shape_pair(CC_INLINE_BIN, lv_ty, rv_ty);' "$dir/c_wavefront_walk_expr.c"
sed -i '233a\                        shape_pair(CC_STMT, lty, rty);' "$dir/c_wavefront_walk_body.c"
sed -i -e '15132a\    shape_pair(CC_TERNARY, tty, fty);' \
    -e '15835a\        shape_prev(prev);' "$dir/c_wavefront_lower.c"
sed -i -e '305a\                        shape_pair(B1_STMT, lwty, k2 == WF_TOK_INT ? 2u : mc->loc_fast[datas[p + 2u]].wf_ty);' \
    -e '2080a\    shape_pair(B1_TERNARY, tw, fw);' "$dir/c_wavefront_opt_b1_sink.c"
mapfile -d '' -t arch < <(BUSTER_HOST_ARCH=vector ./build.sh print-host-flags)
for name in wf_cc wf_opt_cc; do
    sed -e '/^#include <buster\/compiler\/c_wavefront.c>/i#include "shapes.h"' \
        -e 's/_exit(0);/shape_report(); _exit(0);/' tools/wavefront/"$name".c > "$S/shapes/$name.c"
    clang "${arch[@]}" -O2 -fno-strict-aliasing -fsigned-char -ffp-contract=off -fno-pie -no-pie -I"$S/shapes/src" -Itools/wavefront -I"$E" "$S/shapes/$name.c" -o "$S/shapes/$name" > "$S/shapes/$name.log" 2>&1 || { tail "$S/shapes/$name.log"; exit 1; }
done
set -eu
inc="$(clang -print-resource-dir)/include"
printf 'driver\tcorpus\tsite\tvisits\tlow_both_or_prev_zero\tptr_equal_or_prev_set\tptr_different\tptr_one\tother\n' >"$S/shapes.tsv"
for driver in wf_cc wf_opt_cc; do
    level=-O0; if test "$driver" = wf_opt_cc; then level=-O2; fi
    for unit in sqlite3 shell lua33 musl1336 ctest220 raddbg radbin lnk; do
        out="$S/shapes/$driver-$unit"
        mkdir -p "$out"
        (cd "$out"; "$R/build/corpus" "$S/inputs" "$inc" "$S/gui/usr/include" "$unit" "$S/shapes/$driver" "$level") >"$out.counts" 2>"$out.log"
        diff -qr "$out" "$S/probe/$driver-$unit/release"
        test -s "$out.counts"
        awk -v d="$driver" -v u="$unit" '{printf "%s\t%s\t%s\n", d,u,$0}' "$out.counts" >> "$S/shapes.tsv"
    done
done
cmp "$S/shapes.tsv" "$E/shapes.tsv"
set -euo pipefail
printf 'driver\tcorpus\tobjects\tsha256_of_sorted_manifest\n' >"$S/objects.tsv"
for driver in wf_cc wf_opt_cc; do
    for unit in sqlite3 shell lua33 musl1336 ctest220 raddbg radbin lnk; do
        directory="$S/probe/$driver-$unit"
        for variant in "$directory/release" "$directory/counted" "$S/shapes/$driver-$unit"; do
            (cd "$variant"; find . -type f -name '*.o' -print0 | sort -z | xargs -0 sha256sum) > "$variant.txt"
            cmp "$variant.txt" "$directory/release.txt"
        done
        printf '%s\t%s\t%s\t%s\n' "$driver" "$unit" "$(wc -l < "$directory/release.txt")" "$(sha256sum "$directory/release.txt" | cut -d' ' -f1)" >>"$S/objects.tsv"
    done
done
cmp "$S/objects.tsv" "$E/receipts/objects.tsv"
```

[The manifest receipts](receipts/objects.tsv) hash the sorted `sha256sum` lines with names relative
to each output directory. We checked three output trees per driver per input, 3,188 release objects
and two comparisons per object. `diff -qr` also checks the sets of files. This is a check on
instrumentation drift. There is no comparison of a 0C object's bytes to an optimized object's bytes.

## Audit of the evidence

At the second revision `7b7c81d0a91fcd162c4428dadeed119c34592afe` we rebuilt both release
drivers, rebuilt the runner and repeated the individual cases and summary checks above.
The full result TSVs compare byte for byte with this record. To check the recorded hashes,
run `(cd "$E/results"; tail -n +4 ../receipts/recheck.txt | sha256sum --check)`.

We checked the generators, two representative runner IDs, the aggregate counter reader
and summary checker using Clang ASan and UBSan. To check the summary tool itself, removing a
single control result from a scratch copy must give a nonzero exit.

```bash
set -eu
for name in contexts records generic audit readout profile; do
    clang -std=c17 -O1 -g -fsanitize=undefined,address -fno-sanitize-recover=all \
        -Wall -Wextra -Werror "$E/$name.c" -o "build/test-$name"
    case "$name" in
      audit)
        build/test-audit "$E/calls.tsv" build/pinned/buster-wf-cc build/pinned/buster-wf-opt clang gcc varargs-direct
        build/test-audit "$E/values.tsv" build/pinned/buster-wf-cc build/pinned/buster-wf-opt clang gcc fn-open-true;;
      readout)
        cat "$E"/results/{place,calls,control,declarations,contexts,records,generic,demand,profile,run,values,visibility,forms}.tsv |
            build/test-readout > "$S/test-$name.tsv"
        cmp "$S/test-$name.tsv" "$E/summary.tsv";;
      profile)
        build/test-profile "$S/probe" >"$S/test-$name.tsv"
        cmp "$S/test-$name.tsv" "$E/events.tsv";;
      *)
        "build/test-$name" >"$S/test-$name.tsv"
        cmp "$S/test-$name.tsv" "$E/$name.tsv";;
    esac
done
awk -F'\t' 'NR!=20' "$E/results/place.tsv" >"$S/incomplete.tsv"
if build/test-readout <"$S/incomplete.tsv"; then exit 1; fi
```
