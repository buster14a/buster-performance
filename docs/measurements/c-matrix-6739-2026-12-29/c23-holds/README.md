# Two held C23 candidates

These exact heads failed the required self gate on Linux x86-64.
The command was `wf_gates --require-qemu --arch vector --inputs "$INPUTS"`
with the inputs and pinned tools described in [the main record](../README.md).
The checks and expectations are unchanged. No qualification results apply.

## Ellipsis-only variadic functions and va_start, #6768

[5f16ffb3e](https://github.com/buster14a/buster/commit/5f16ffb3ec281c404c8f0c976b2a6500595e1797)
· [Gate log](6768/wf_gates.log) · [Hashes](6768/hashes.txt)
· [16 programs](6768/cvastart.c) · [160 observations](6768/results.tsv)
· [Edition results](6768/edition.tsv).

The focused tests pass with GCC, Clang, cc, opt and strict opt in C23
and GNU23. However, the optimizer now fails the existing K&R call and
declarator tests, the unity ABI test, attribute placement, verification
and inline controls. It passes only 225 of 230 value fixtures.

[Ten focused GNU17 calls](6768/openargs.c) · [Selector 5dbde77e6](6768/parent.tsv)
· [Candidate](6768/openargs.tsv). The parent passes all 50 observations.
On the patch, cases 2, 3 and 9 return 1 in opt and strict opt. All three
use a K&R definition with a floating argument. The optimizer reports
verified code. Both references and buster-cc return zero. Preserve the
default promotions on earlier modes and reconcile with #6665 before
rerunning. A non-prototype declaration and an ellipsis-only prototype
cannot share the same call conversion rule.

## UTF-8 character constants, #6769

[b70ad78a4](https://github.com/buster14a/buster/commit/b70ad78a42b54436d5e4e15ebcf2c53a0caa536e)
· [Gate log](6769/wf_gates.log) · [Hashes](6769/hashes.txt)
· [16 programs](6769/cu8.c) · [160 observations](6769/results.tsv)
· [Edition results](6769/edition.tsv).

The references pass all 16 cases. The three Buster configurations pass
13 per mode and fail 5, 6 and 15, which test the type of string literals
tracked in #6830. The existing values fixture expects a character-constant
diagnostic on two pre-C23 cases. The candidate rejects both with a generic
unexpected-token message. Keep the two separate preprocessing tokens where
required and fix the diagnostic without weakening the gate.

[Edition source](edition.c) applies to both candidates. Each passes six
of 24 in C23 and seven in GNU23 in the three Buster configurations.
These are separate branches of #6776. The ordinary focused fixtures came
from DeepSeek Flash jobs 261229-035950-5402 and 261229-035955-ad14.

## Reproduction

Set NEW to the applicable build and ORACLE to GCC. For each suite use a
fresh directory with its source. Use `SRC=cu8.c` for the second head.
For the wider comparison use `SRC=edition.c` and `LAST=24`. For the earlier
dialect controls set `SRC=openargs.c`, `LAST=10` and `MODES=gnu17`.

```bash
SRC=cvastart.c
LAST=16
TAGS="gcc clang cc opt strict"
MODES="c23 gnu23"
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
                link=0
                clang -no-pie "$obj" -o sample 2>> "$obj.log" || link=$?
                if [[ "$link" = 0 ]]; then
                    run=0
                    timeout 5 ./sample || run=$?
                fi
            else
                test ! -f "$obj"
            fi
            details=$(tr '\t' ' ' < "$obj.log" | paste -sd '|' -)
            printf '%s\t%s\t%s\t%d\t%s\t%s\t%s\n' "$k" "$tag" "$mode" "$compile" "$link" "$run" "${details:--}" >> results.tsv
        done
    done
done
```
