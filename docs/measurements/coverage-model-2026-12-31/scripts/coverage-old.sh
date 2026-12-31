#!/usr/bin/env bash
# coverage-old.sh STEP...: does a defect run code that no test had run? For R1 (07992c42), whose defects nobody had reported yet.
#   build      R1's drivers with source coverage, into $COV/cover-old
#   base       what R1's own tests run: its fixtures at five levels, its wf_gen's cases, Csmith, and the pinned corpora
#   control    the value fixtures that came after R1: some have to run code that the base never ran
#   programs   each development program that is wrong on R1, with a profile of its own
#   report     coverage/defects-new-code.tsv: for each program, how many counters it runs that the base never ran
# The fixture suites' own command lines (options, messages) aren't in the base, so the share of defects with new code is an upper bound.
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
[ -d "$src" ] || git -C "${BUSTER:-/home/user/buster}" worktree add -q --detach "$src" "$rev"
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
# The base is what 23 December had. The corpora come by H's wf_gates, whose unit list also has H's fixtures (src/samples/compiler): many of those are the
# regression tests of the defects in question, so the drivers it gets are wrappers that keep them out of the profile.
step_base() {
    export LLVM_PROFILE_FILE="$old/prof/base-%4m.profraw"
    rm -f "$old"/prof/base-*.profraw
    for w in cc opt; do
        printf '#!/bin/sh\ncase "$*" in *"/src/samples/compiler/"*) LLVM_PROFILE_FILE=/dev/null; export LLVM_PROFILE_FILE ;; esac\nexec %s "$@"\n' "$old/$w" > "$old/$w.corpora"
        chmod +x "$old/$w.corpora"
    done
    cd "$src" || exit 1
    find tests/wavefront -name '*.c' | sort | xargs -P 4 -I{} bash -c '
        d=$(dirname "$3"); o=$(mktemp -d)
        timeout 60 "$1" -w -I"$d" -c "$3" -o "$o/a.o" > /dev/null 2>&1
        for l in -O1 -O2 -O3 -Os; do timeout 60 "$2" "$l" -w -I"$d" -c "$3" -o "$o/a.o" > /dev/null 2>&1; done
        rm -rf "$o"' _ "$old/cc" "$old/opt" {}
    clang -O2 -w -Isrc -Itools/wavefront tools/wavefront/wf_gen.c -o "$old/wf_gen" -lm
    for mode in "init 1..2000" "expr 1..6000"; do
        "$old/wf_gen" run --mode ${mode% *} --cases ${mode#* } --no-shrink --wf-cc "$old/cc" --jobs 4 2>&1 | tail -2 | head -1
        "$old/wf_gen" run --mode ${mode% *} --cases ${mode#* } --no-shrink --wf-cc "$old/opt" --wf-arg -O2 --jobs 4 2>&1 | tail -2 | head -1
    done
    "$cov/tools/wf_opt_diff" csmith --seeds 1..160 --wf-cc "$old/cc" --wf-opt "$old/opt" --clang clang --csmith csmith --csmith-include /usr/include/csmith --jobs 4 --dir "$TMPDIR/csmith" 2>&1 | tail -3 | head -1
    cd "$cov/src-00bf3038" || exit 1
    timeout 3000 "$cov/tools/wf_gates" --only build,objcheck --arch vector --linker clang --inputs "$cov/inputs" --clang "$(command -v clang)" --tmp "$old/gates" --parent-cc "$old/cc.corpora" --parent-opt "$old/opt.corpora" > "$TMPDIR/corpora.log" 2>&1
    grep -E "inventory|parent-.*can't compile" "$TMPDIR/corpora.log" | grep -v samples/compiler | head
    "$llvm/llvm-profdata" merge -sparse "$old"/prof/base-*.profraw -o "$old/base.profdata"
    ls -la "$old/base.profdata"
}
# The control: value fixtures of H that came after R1. The base must not know what they run, so some of them have to run something new.
step_control() {
    git -C "$cov/src-00bf3038" diff --name-status -M 07992c42 00bf3038 -- tests/wavefront/values src/samples/compiler/values | awk '$1 == "A" && $2 ~ /\.c$/ { print $2 }' > "$old/later.txt"
    while read -r f; do
        rm -f "$old/prof/one-"*
        name=$(basename "$f" .c)
        (cd "$cov/src-00bf3038" && for d in cc "opt -O2"; do LLVM_PROFILE_FILE="$old/prof/one-%4m.profraw" timeout 60 "$old"/$d -w -I"$(dirname "$f")" -c "$f" -o "$TMPDIR/later.o" > /dev/null 2>&1; done)
        "$llvm/llvm-profdata" merge -sparse "$old"/prof/one-*.profraw -o "$old/later-$name-both.profdata" 2> /dev/null
    done < "$old/later.txt"
    python3 -B "$here/scripts/coverage-old.py" "$old" "$old/later.tsv" later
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
