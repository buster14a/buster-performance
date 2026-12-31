#!/usr/bin/env bash
# coverage-old.sh STEP...: does a defect run code that no test had run? For R1 (07992c42), whose defects nobody had reported yet.
#   build      R1's drivers with source coverage, into $COV/cover-old
#   base       what R1's tests run: its fixtures at five levels, the eight corpora, and the generators' fixed cases of the merge queue
#   programs   each development program that is wrong on R1, with a profile of its own
#   report     coverage/defects-new-code.tsv: for each program, how many counters it runs that the base never ran
# The fixture suites' own command lines (options, messages) aren't in the base, so the numbers are upper bounds.
set -uo pipefail
cov=${COV:-/dev/shm/cov}
rev=07992c42
src=$cov/src-$rev
old=$cov/cover-old
here=$(cd "$(dirname "$0")/.." && pwd)
llvm=/usr/lib/llvm-23/bin
host=(-march=x86-64-v4 -maes -mgfni -mvaes -mavx512vbmi -mavx512vbmi2 -mavx512vpopcntdq -mavx512bitalg -mavx512vnni -mtune=znver5)
export TMPDIR=$old/tmp
mkdir -p "$old/prof" "$TMPDIR"
step_build() {
    rm -rf "$old/src" && mkdir "$old/src"
    git -C "$src" archive HEAD src tools/wavefront | tar -x -C "$old/src"
    cd "$old/src" || exit 1
    f=$(grep -rl 'static inline void wf_sys_exit(int code)' src tools | head -1)
    perl -0pi -e 's/(__attribute__\(\(noreturn\)\) static inline void wf_sys_exit\(int code\)\n\{\n)/extern int __llvm_profile_write_file(void);\n$1    (void)__llvm_profile_write_file();\n/' "$f"
    grep -q __llvm_profile_write_file "$f" || exit 1
    flags=(-O0 "${host[@]}" -fno-strict-aliasing -fsigned-char -ffp-contract=off -fno-pie -no-pie -w -Isrc -fprofile-instr-generate -fcoverage-mapping)
    clang "${flags[@]}" tools/wavefront/wf_cc.c -o "$old/cc" -lm &
    clang "${flags[@]}" tools/wavefront/wf_opt_cc.c -o "$old/opt.real" -lm &
    wait
    printf '#!/bin/sh\nexec %s/opt.real --wf-opt "$@"\n' "$old" > "$old/opt"
    chmod +x "$old/opt"
    ls -la "$old/cc" "$old/opt.real"
}
step_base() {
    export LLVM_PROFILE_FILE="$old/prof/base-%4m.profraw"
    cd "$src" || exit 1
    find tests/wavefront -name '*.c' | sort | xargs -P 2 -I{} bash -c '
        d=$(dirname "$3"); o=$(mktemp -d)
        timeout 60 "$1" -w -I"$d" -c "$3" -o "$o/a.o" > /dev/null 2>&1
        for l in -O1 -O2 -O3 -Os; do timeout 60 "$2" "$l" -w -I"$d" -c "$3" -o "$o/a.o" > /dev/null 2>&1; done
        rm -rf "$o"' _ "$old/cc" "$old/opt" {}
    cd "$cov/src-00bf3038" || exit 1
    timeout 3000 "$cov/tools/wf_gates" --only build,objcheck --arch vector --linker clang --inputs "$cov/inputs" --clang "$(command -v clang)" --tmp "$old/gates" --parent-cc "$old/cc" --parent-opt "$old/opt" > "$TMPDIR/corpora.log" 2>&1
    grep -E "can't compile|inventory" "$TMPDIR/corpora.log" | head
    printf '%s\n' "init 1..2000" "expr 1..6000" "wide 1..4000" | while read -r mode cases; do
        "$cov/tools/wf_gen" run --mode "$mode" --cases "$cases" --no-shrink --wf-cc "$old/cc" --jobs 2 > /dev/null 2>&1
        "$cov/tools/wf_gen" run --mode "$mode" --cases "$cases" --no-shrink --wf-cc "$old/opt" --wf-arg -O2 --jobs 2 > /dev/null 2>&1
    done
    for c in "base 1..1500" "v3 1..600" "v4 1..600"; do
        "$cov/tools/wf_calls" run --config ${c% *} --cases ${c#* } --no-shrink --cc "$old/cc" --opt "$old/opt" --jobs 2 > /dev/null 2>&1
    done
    "$cov/tools/wf_tokfuzz" run --cc "$old/cc" --opt "$old/opt" --seed 6325 --per-unit 1 --jobs 2 --max-findings 0 --dir "$TMPDIR/tok" $(find "$src/tests/wavefront/values" -name '*.c' | sort) > /dev/null 2>&1
    "$llvm/llvm-profdata" merge -sparse "$old"/prof/base-*.profraw -o "$old/base.profdata"
    ls -la "$old/base.profdata"
}
step_programs() {
    awk -F'\t' '$3 == "07992c42" && $4 == "wrong" && $2 != "ld" { print $1, $2 }' "$here/development/results.tsv" | while read -r name on; do
        rm -f "$old/prof/one-"*
        where=$(mktemp -d)
        t="$old/cc"
        [ "$on" = cc ] || t="$old/opt -$on"
        (cd "$where" && LLVM_PROFILE_FILE="$old/prof/one-%4m.profraw" LIB="$here/development/lib.sh" CLANG=clang GCC=gcc CC_OLD="$old/cc" T="$t" timeout 120 bash "$here/development/programs/$name.sh" > verdict 2>&1; tail -1 verdict | cut -c1-60)
        "$llvm/llvm-profdata" merge -sparse "$old"/prof/one-*.profraw -o "$old/one-$name-$on.profdata" 2> /dev/null
        rm -rf "$where"
    done
}
step_report() { python3 -B "$here/scripts/coverage-old.py" "$old" "$here/coverage/defects-new-code.tsv"; }
for s in "$@"; do "step_$s"; done
