# C23 inferred declarations at 72edb4ba1

[Source](https://github.com/buster14a/buster/commit/72edb4ba1486060a0711ee2e00c1023fa5a19bee)
· [Gate log](wf_gates.log) · [Binary hashes](binary-sha256.txt) ·
[Selector parent](../6740/review-5dbde77e6/README.md)

All 16 gates passed on Linux x86-64, including QEMU and sanitizers.
Use the [local build procedure](../6741/README.md) with the source above
and [pinned tools](../../inventory/README.md). C23 type inference is
indexed at 6.7.10 of [N3220](../../standards/README.md).

- [Sixteen independent programs](cauto.c) passed in [160 runs](results.tsv)
  spanning GCC 16.2.0, Clang 23.1.4, buster-cc, buster-opt with verification
  and buster-opt with strict optimization, in ISO and GNU modes. Tests include
  qualifier preservation, conversions, evaluation count and type identity.
- In the [edition sample](edition/edition.c), each Buster configuration
  [passes](edition/results.tsv) 6/24 in C23 with pedantic errors and 7/24
  in GNU23. Case 7 now produces the right long object. The selector alone
  rejected this unit. Both references pass all 24 in both modes.
- [Additional cases](edge/edge.c) 1–10 cover storage duration, typedef
  ambiguity, parentheses, qualification, explicit types, aggregates
  and pointer chaining. [Results](edge/results.tsv) agree for nine programs
  across all five configurations and both modes. In case 4 GCC and Buster
  parse the still-visible typedef as a type specifier and diagnose the
  missing declarator. Clang infers a new object and the program passes.
- Cases 11–18 are compile-only controls. GCC rejects all eight, Clang
  accepts the comma declaration in both modes and the pointer declarator
  in GNU23. Both Buster drivers and the strict optimizer reject seven.
  They accept case 17, an assignment through a const lvalue.
  [#6496](https://github.com/buster14a/buster/issues/6496) owns this
  constraint. [Explicit](qual/plain.c) and [inferred](qual/infer.c)
  [comparisons](qual/results.tsv) isolate it from type inference.
  Even at ddd68523f both drivers silently produce an object for the
  explicit declaration under C17. Never link or run these diagnostic units.

## Reproduction

In a fresh directory set `NEW` to the retained gate output, `PARENT` to
the selector's gate output at 5dbde77e6, `BASE` to the ddd68523f baseline
and `ORACLE` to the GCC driver. Copy the corresponding source locally.
Use `SRC=cauto.c LAST=16`, `SRC=edition.c LAST=24` or
`SRC=edge.c LAST=18`, each in its own empty directory.

```bash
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
            if [[ "$compile" = 0 && "$SRC" = edge.c && "$k" -gt 10 ]]; then
                test -s "$obj"
            elif [[ "$compile" = 0 ]]; then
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

In a separate fresh directory with plain.c and infer.c, run the qualification
comparison. Keep the system locale for the first diagnostic.

```bash
printf 'driver\tmode\tform\tcompile\tobject\tmessage\n' > results.tsv
for tag in gcc clang base-cc base-opt parent-cc parent-opt cc opt; do
    case "$tag" in
      gcc) args=("$ORACLE" -O2) ;;
      clang) args=(clang -O2) ;;
      base-cc) args=("$BASE/buster-cc") ;;
      base-opt) args=("$BASE/buster-opt" -O2 --opt-list --opt-verify) ;;
      parent-cc) args=("$PARENT/buster-cc") ;;
      parent-opt) args=("$PARENT/buster-opt" -O2 --opt-list --opt-verify) ;;
      cc) args=("$NEW/buster-cc") ;;
      opt) args=("$NEW/buster-opt" -O2 --opt-list --opt-verify) ;;
    esac
    for mode in c17 gnu17 c23 gnu23; do
        for form in plain infer;do
            case "$tag-$mode" in base-*-*23) continue;; esac
            case "$form-$mode" in infer-*17) continue;; esac
            obj=$tag.$mode.$form.o
            flags=("-std=$mode")
            if [[ "$mode" == c* ]]; then flags+=(-pedantic-errors); fi
            rc=0
            "${args[@]}" "${flags[@]}" -c "$form.c" -o "$obj" > "$obj.log" 2>&1 || rc=$?
            present=0
            if test -s "$obj"; then present=1; fi
            message=$(head -1 "$obj.log"|tr '\t' ' ')
            printf '%s\t%s\t%s\t%s\t%s\t%s\n' "$tag" "$mode" "$form" "$rc" "$present" "${message:--}" >> results.tsv
        done
    done
done
```
