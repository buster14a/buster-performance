# Two failures during the differential checks

Both were present without any tail sharing. The separate fixes branch is `codex/5763-tail-merging-fixes`, at `6343cab5513084c774b2fcf11b27b265fc95d11a` on `560d650c9f636f49f7e87ac10687f62c8c5779d1`. The [patch](../kit/fixes.patch) includes only the fixes and their tests and documentation.

## The compiler made a diagnostic more precise

[#6560](https://github.com/buster14a/buster/pull/6560) started writing `path:line: error: ` before the reason for an error. `wf_opt_diff` compares the start of that reason with the known failure list. The generated pathname changes each run, so [all 104 entries failed to match](../checks/yarpgen-before.log). These are 26 expected refusals at four optimization levels. The list is unchanged.

The harness now recognizes the extra location only for the exact compilation unit and a decimal line number followed by `: error: `. A different reason must still fail. The [new self-test failed before the change](../checks/before.log). [All 47 checks passed with it](../checks/after.log). I also checked [the old diagnostic](../checks/test-legacy.log), [a long path containing the delimiters](../checks/test-long.log) and [a mismatched reason](../checks/test-reject.log). See the [differential commands](../steps.md#focused-tests-and-compiler-checks) for the full rerun.

## B1 could crash before it retried

Csmith 2.3.0 seed 803 ran out of SSA instructions when lowering a global pointer. In the debugger, `wf_b1_addr_of` returned `BUSTER_WF_IR_VAL_NONE` with `draft_count == draft_cap == 9688`. `wf_b1_materialize_rval_cold` passed that sentinel to `wf_opt_ssa_val_ty`, which expects a value. The latter interpreted it as a tagged variable read. Skipping the load in this case keeps the original capacity refusal, so B1 retries the function with more space.

[The reduced case](reduced.c) fills the first 8,192 slots with 1,024 increments. The address needed for the final load comes next. [The test](../kit/fixes.patch) requires exactly one capacity refusal, one verified function and an interpreted result of 1,024. It crashed before the change and [passed afterward](b1-after.log). The [compiler matrix](crash.tsv) uses exit 139 for SIGSEGV. The seed failed at `-O2` and `-O3` on both base revisions and all three prototypes. The reduction also failed at `-O1`. Both programs compile at all three levels after the fix, whether the short-return experiment is present or absent.

## Reproduction

Use an empty scratch directory and the base checkout and exported variables from [the main instructions](../steps.md#inputs-and-revisions), through the production builds. Keep the four original drivers there. The code at `560d650c9` uses the same compile and link options. `release` includes the placement object with zero padding for the sweep. The extra build called `trialfix` uses the trial with only the B1 fix and omits the placement object.


```bash
sha=560d650c9f636f49f7e87ac10687f62c8c5779d1
for side in current fixed; do
    mkdir -p "$W/$side"
    git archive "$sha" src | tar xf - -C "$W/$side"
done
mkdir -p "$W/fixed/docs/commands"
git show "$sha:docs/commands/wavefront-optimizer.md" > "$W/fixed/docs/commands/wavefront-optimizer.md"
patch -d "$W/fixed" -p1 < "$R/kit/fixes.patch"
read -r -a link < <(sed -n 's/^buster-opt link //p' src/buster/app/drivers.flags)
read -r -a ccflags < <(sed -n 's/^buster-cc compile //p' src/buster/app/drivers.flags)
for side in current fixed; do
    (
        cd "$W/$side"
        release "$side"
        clang "${arch[@]}" "${ccflags[@]}" -Isrc -c src/buster/app/cc.c -o "$W/$side/cc.o"
    )
done
cmp "$W/current/cc.o" "$W/fixed/cc.o"
mkdir -p "$W/fixed-include/buster/compiler/opt"
cp "$W/fixed/src/buster/compiler/opt/b1.c" "$W/fixed-include/buster/compiler/opt/"
cmp "$W/current/src/buster/compiler/opt/b1.c" "$W/fast/src/buster/compiler/opt/b1.c"
(
    cd "$W/fast"
    clang "${arch[@]}" "${compile[@]}" -I"$W/fixed-include" -Isrc src/buster/app/opt.c -o "$W/trialfix.opt" "${link[@]}"
)
```

Apply the new B1 test to each version of the compiler.


```bash
for side in current fixed; do
    clang -std=c17 -O1 "${arch[@]}" -fno-strict-aliasing -Wall -Wextra -Werror -Wno-unused-function \
        -I"$W/$side/src" "$W/fixed/src/tests/compiler/opt/b1.c" -lm -o "$W/$side/b1"
done
ulimit -c 0
if "$W/current/b1" --op-families; then exit 1; else test $? -eq 139; fi
"$W/fixed/b1" --op-families
```

Reproduce the matrix on a Linux host with Csmith and its headers. Run the crashing compilers as child processes in Bash. Some shells print a signal notice even with the compiler's diagnostics redirected.


```bash
(
cd "$W"
mkdir -p crash
csmith --seed 803 --no-volatiles --no-volatile-pointers -o crash/seed.c
cp "$R/fixes/reduced.c" crash/reduced.c
ulimit -c 0
printf 'program\tbuild\tlevel\tstatus\tobject_sha256\n'
for which in seed reduced; do
    for b in base fast zero wide current fixed trialfix; do
        exe="$W/$b.opt"
        for opt in 1 2 3; do
            rc=0
            obj="crash/$which.$b.$opt.o"
            "$exe" -w -Wno-incompatible-pointer-types -fno-strict-aliasing "-O$opt" --opt-verify -I/usr/include/csmith \
                -c "crash/$which.c" --opt-strict -o "$obj" >/dev/null 2> "crash/$which.$b.$opt.log" || rc=$?
            if [[ $which == seed && $opt == 1 || $b == fixed || $b == trialfix ]]; then
                test "$rc" = 0
                sha=$(sha256sum "$obj" | cut -d' ' -f1)
            else
                test "$rc" = 139
                sha=-
            fi
            printf '%s\t%s\t%s\t%s\t%s\n' "$which" "$b" "$opt" "$rc" "$sha"
        done
    done
done
)
```

To check the separate harness change, use the `difftools` binaries from [the differential tests](../steps.md#focused-tests-and-compiler-checks). Compile the new self-tests first with the old implementation and then with the fixed one. The last two commands exercise the same refusal on a long pathname that includes both delimiters. Only the expected reason changes.

```bash
(
d=$W/difftools
src=src/tests/compiler/opt/diff.c
{
    sed '/^struct DiffCheck$/,$d' "$W/current/$src"
    sed -n '/^struct DiffCheck$/,$p' "$W/fixed/$src"
} > "$W/before.c"
clang -O2 -Wall -Wextra -Werror "$W/before.c" -o "$d/before"
clang -O2 -Wall -Wextra -Werror "$W/fixed/$src" -o "$d/wf_opt_diff_our_fix"
if "$d/before" self-test --wf-opt "$d/buster-opt"; then exit 1; fi
"$d/wf_opt_diff_our_fix" self-test --wf-opt "$d/buster-opt"
(
    cd "$W"
    dir=$(printf 'case:7: error: (fixture): path/%0190d/%0190d/%0190d' 1 2 3)
    mkdir -p "$dir"
    printf 'int main(void) { return 0; }\n' > "$dir/good.c"
    printf 'extern int a[536870912];\nint main(void) { return 0; }\n' > "$dir/size.c"
    for level in O0 O1 O2 O3; do
        printf 'size.c\t%s\trefused: type or object size reaches 2^31 bytes\t#5311\n' "$level"
    done > "$dir/known.tsv"
    sed 's/type or object size reaches 2\^31 bytes/array dimension reaches 2^31/' "$dir/known.tsv" > "$dir/wrong.tsv"
    args=(units --wf-cc "$d/buster-cc" --wf-opt "$d/buster-opt" --objcheck "$d/wf_objcheck" --clang "$(command -v clang)" --jobs 2)
    "$d/wf_opt_diff_our_fix" "${args[@]}" --known "$dir/known.tsv" "$dir/"{good,size}.c
    if "$d/wf_opt_diff_our_fix" "${args[@]}" --known "$dir/wrong.tsv" "$dir/"{good,size}.c; then exit 1; fi
)
)
```

The [full gate](gates.log) covers the 14 default gates, MSan, TSan, Csmith, number and gen. The [release comparison](verify.log) checks the `buster-cc` objects byte for byte. It also checks the fixed p0 optimizing driver on the original three units and all 38 additional objects in the runtime builds, then the 12 linked executables against the same manifests. The `wf_opt_diff` check in that log compares seed 803 with Clang. Use [the same workflow](../steps.md#compile-throughput) for the separate throughput run, with base `560d650c9` and the fixes commit as head.

The [9700X comparison](sweep/report.txt) passed all eight corpora at all eight placements. The slowest ratio was 1.0053 on `musl1336`. No cell needed a retest. Use `check_report "$R/fixes/sweep"` from the [offline instructions](../steps.md#compile-throughput). The [before-and-after object comparison](gates-before-after.log) found byte-identical results on 1,839 units at each of `-O0` and `-O2`, and the `equiv` gate passed. See the [outstanding diagnostic checks](../yarpgen/README.md) for what the full runs could not verify.
