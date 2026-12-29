# SSE2 scalar dword shifts after source review

[Head d2b5f3ee1](https://github.com/buster14a/buster/commit/d2b5f3ee1958e9ddf6cc4cb593749b3085747073)
includes main at 91a7bc4f3. The folder now uses `wf_ce_lane_cold`
for every source lane before allocating the result, including that reader’s
overlapping relocation and fixup checks. The diagnostic changes apply only to
the new 128-bit dword operations. Existing qword behavior is separate.

[All 16 gates](wf_gates.log) passed with
`wf_gates --require-qemu --arch vector --inputs "$INPUTS"` on the same hosts
and inputs as the [parent run](../README.md). [Programs](binary-sha256.txt)

The separate, unmodified module check still fails on two inherited
`wf_si_is_lazy` references under [#6818](https://github.com/buster14a/buster/issues/6818).
[Actual output](original.log) · [Comparison](trial.log) with
[#6821](https://github.com/buster14a/buster/pull/6821) applied to the table
alone. The comparison has zero findings. Keep the candidate on hold until
the unmodified check succeeds on the integrated revision.

Repeat the [header and count probes](../README.md) with NEW set to this build,
and the [query probe](../../../inventory/README.md) for the two Buster drivers
only, using the same baseline names and updated driver paths.

* The 120 [header results](../results.tsv) and 90 [count results](../counts/results.tsv)
  compared byte for byte with the first revision. All 120 header programs,
  60 immediate or variable controls and 24 static controls passed. GCC alone
  rejected six static initializers. [Hashes](sse-sha256.txt)
* [Instruction sets](lowering.tsv) differ only by an added LEA on optimized
  cases 21 through 24, outside the three changed shift cases. Both optimized
  configurations agree.
* All six [query files](query-sha256.txt) and the [52 run entries](../query-runs.tsv)
  matched the earlier candidate. [Three changed names](../changes.tsv)
  remain separately visible for each driver and each supported mode.

## Adjacent qword controls for #6832

[Source](qword.c) · [90 compile-only observations](qword.tsv)

Both Buster drivers still answer no in cases 1 and 2, fail static
initializers 3 and 4, and compile variable-count case 5. GCC and Clang
answer yes, and only Clang accepts the initializers. Neither Buster driver
takes a vector count in an evaluated call or under sizeof (6 through 9).
This is a scope check. Run these commands in a new directory containing qword.c
with NEW set as above. The output is stored as qword.tsv.

```bash
SRC=qword.c
LAST=9
TAGS="gcc clang cc opt strict"
MODES="c17 gnu17"
set -euo pipefail
export LC_ALL=C
printf 'case\tdriver\tmode\tcompile\tlink\trun\tmessages\n' > results.tsv
for k in $(seq 1 "$LAST"); do
    for tag in $TAGS; do
        case "$tag" in
            gcc) args=("$ORACLE" -O2) ;;
            clang) args=(clang -O2) ;;
            cc) args=("$NEW/buster-cc") ;;
            opt) args=("$NEW/buster-opt" -O2 --opt-list --opt-verify) ;;
            strict) args=("$NEW/buster-opt" -O2 --opt-strict --opt-list --opt-verify) ;;
        esac
        for mode in $MODES; do
            flags=("-std=$mode" "-DBUSTER_CASE=$k")
            if [[ "$mode" == c* ]]; then flags+=(-pedantic-errors); fi
            obj=$k.$tag.$mode.o
            compile=0
            link=-
            run=-
            "${args[@]}" "${flags[@]}" -c "$SRC" -o "$obj" > "$obj.log" 2>&1 || compile=$?
            if [[ "$compile" = 0 ]]; then
                test -s "$obj"
            else
                test ! -f "$obj"
            fi
            details=$(tr '\t' ' ' < "$obj.log" | paste -sd '|' -)
            printf '%s\t%s\t%s\t%d\t%s\t%s\t%s\n' "$k" "$tag" "$mode" "$compile" "$link" "$run" "${details:--}" >> results.tsv
        done
    done
done
```
