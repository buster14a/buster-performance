#!/usr/bin/env bash
# coverage.sh PART...: PROTOCOL.md, B6. Runs H's tests with the instrumented drivers of build-coverage.sh and keeps the profiles apart by part:
#   suites     the fixture suites of wf_gates (--fixture), with buster-cc, and with buster-opt where a suite takes it
#   levels     every C file of src/samples/compiler, by buster-cc and by buster-opt at -O1, -O2, -O3 and -Os
#   corpora    the eight corpora and the value fixtures, as wf_gates' objcheck gate compiles them (--parent-cc, --parent-opt)
#   generated  the merge queue's fixed cases of wf_gen, wf_calls, wf_tokfuzz and Csmith
# then `report` writes coverage/PART.json and coverage/files.tsv. Tools are H's, in $COV/tools; inputs those of `fetch-pinned wavefront` in $COV/inputs.
set -uo pipefail
cov=${COV:-/dev/shm/cov}
src=$cov/src-00bf3038
here=$(cd "$(dirname "$0")/.." && pwd)
cc=$cov/cover/cc
opt=$cov/cover/opt
tools=$cov/tools
llvm=/usr/lib/llvm-23/bin
export TMPDIR=$cov/cover/tmp
mkdir -p "$TMPDIR" "$cov/cover/prof" "$here/coverage"
profile() { export LLVM_PROFILE_FILE="$cov/cover/prof/$1-%4m.profraw"; }
part_suites() {
    profile suites
    cd "$src" || exit 1
    wf=$cov/cover/wf-plain
    [ -x "$wf" ] || clang -O1 -march=x86-64-v4 -maes -mgfni -mvaes -mavx512vbmi -mavx512vbmi2 -mavx512vpopcntdq -mavx512bitalg -mavx512vnni -fno-strict-aliasing -fsigned-char -ffp-contract=off -w -Isrc src/tests/compiler/driver.c -o "$wf" -no-pie -lm
    {
        for s in pragma cond attributes diag required pptok sema target outside values; do echo "$s $cc clang"; done
        for s in batch options driver; do echo "$s $cc clang $wf"; done
        for s in errors names references tables; do echo "$s $cc clang $opt"; done
        for s in pragma attributes sema outside; do echo "$s $opt clang -O2"; done
        echo "diag $opt clang"
        echo "values $opt clang"
    } | xargs -P 2 -L 1 bash -c 'timeout 900 "$0" --fixture "$@" > "$TMPDIR/$(basename "$2")-$1.log" 2>&1; echo "$1 $(basename "$2"): status $?: $(tail -1 "$TMPDIR/$(basename "$2")-$1.log" | cut -c1-140)"' "$tools/wf_gates"
}
part_levels() {
    profile levels
    cd "$src" || exit 1
    find src/samples/compiler -name '*.c' | sort | xargs -P 2 -I{} bash -c '
        d=$(dirname "$3"); o=$(mktemp -d)
        timeout 60 "$1" -w -I"$d" -c "$3" -o "$o/a.o" > /dev/null 2>&1
        for l in -O1 -O2 -O3 -Os; do timeout 60 "$2" "$l" -w -I"$d" -c "$3" -o "$o/a.o" > /dev/null 2>&1; done
        rm -rf "$o"' _ "$cc" "$opt" {}
}
part_corpora() {
    profile corpora
    cd "$src" || exit 1
    timeout 3000 "$tools/wf_gates" --only build,objcheck --arch vector --linker clang --inputs "$cov/inputs" --clang "$(command -v clang)" --tmp "$cov/cover/gates" --parent-cc "$cc" --parent-opt "$opt" > "$TMPDIR/corpora.log" 2>&1
    echo "corpora: status $?: $(grep -c PASS "$TMPDIR/corpora.log") passes"
    grep -E 'FAIL|objcheck' "$TMPDIR/corpora.log" | head -20
}
part_generated() {
    profile generated
    cd "$src" || exit 1
    k=src/samples/compiler
    printf '%s\n' "init 1..2000" "expr 1..6000" "wide 1..4000" | while read -r mode cases; do
        "$tools/wf_gen" run --mode "$mode" --cases "$cases" --known $k/gen/known.tsv --wf-cc "$cc" --jobs 2 2>&1 | tail -1
        "$tools/wf_gen" run --mode "$mode" --cases "$cases" --known $k/gen/known.tsv --wf-cc "$opt" --wf-arg -O2 --jobs 2 2>&1 | tail -1
    done
    for c in "base 1..1500" "v3 1..600" "v4 1..600"; do
        "$tools/wf_calls" run --config ${c% *} --cases ${c#* } --cc "$cc" --opt "$opt" --known $k/calls/known.tsv --jobs 2 2>&1 | tail -1
    done
    "$tools/wf_opt_diff" csmith --seeds 1..160 --wf-cc "$cc" --wf-opt "$opt" --clang clang --csmith csmith --csmith-include /usr/include/csmith --jobs 2 --dir "$TMPDIR/csmith" 2>&1 | tail -3
    "$tools/wf_tokfuzz" run --cc "$cc" --opt "$opt" --seed 6325 --per-unit 1 --jobs 2 --max-findings 0 --dir "$TMPDIR/tok" $(find $k/values -name '*.c' | sort) 2>&1 | tail -1
}
part_report() {
    parts=$(ls "$cov/cover/prof" | sed 's/-.*//' | sort -u)
    for p in $parts; do "$llvm/llvm-profdata" merge -sparse "$cov/cover/prof/$p"-*.profraw -o "$cov/cover/$p.profdata"; done
    "$llvm/llvm-profdata" merge -sparse "$cov"/cover/*.profdata -o "$cov/cover/all.merged"
    for p in $parts all; do
        data=$cov/cover/$p.profdata
        [ "$p" != all ] || data=$cov/cover/all.merged
        "$llvm/llvm-cov" export -summary-only -instr-profile "$data" "$cc" -object "$opt" > "$here/coverage/$p.json"
    done
    python3 "$here/scripts/coverage-table.py" "$here/coverage"
}
for part in "$@"; do "part_$part"; done
