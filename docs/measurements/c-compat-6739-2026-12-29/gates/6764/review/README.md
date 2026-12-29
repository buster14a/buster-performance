# Boolean conditional pointer review at b3af29a8f

[Source revision](https://github.com/buster14a/buster/commit/b3af29a8f95ddc9fb0a5839bcbce1b10beccbe68) · [review](https://github.com/buster14a/buster/pull/6837)
· [pinned compilers](../../../README.md). Linux x86-64.
The five configurations are GCC 16.2.0, Clang 23.1.4, buster-cc,
buster-opt with verification and buster-opt with strict verification.

* [ISO C23](booliso/results.tsv) and [GNU23](boolreview/results.tsv)
  pass the first nine cases on all five. They check conditional types
  with `_Generic`, integer promotions and the valid null constant
  `(void *)false`. A qualified void pointer is not a null pointer
  constant. The comma in `(x, false)` prevents an integer constant
  expression here. See C23 6.3.2.3 and 6.5.15.
* In GNU23, pointer arithmetic on a void pointer increments by one byte.
  Cases 10, 11 and 12 fail only on buster-cc. Case 13 passes everywhere.
* [Invalid returns](boolneg/results.tsv) are compile-only. The regular
  Buster paths accept all six invalid forms in both modes. The optimizer
  listing records fallback to O0. Both references diagnose all six in
  each mode. A strict optimizer refusal is recorded separately and gives
  no credit for a correct diagnostic from the regular drivers.

These observations block source clearance. Rerun after correcting the
common type of these expressions and the fallback behavior.

## Reproduction

Set `NEW` to the directory holding the drivers and `ORACLE` to the GCC
binary. Use Clang 23.1.4 on PATH. In each fresh folder run this Bash.

```bash
case "${PWD##*/}" in
    booliso) SRC=booliso.c; LAST=9; MODES=c23 ;;
    boolreview) SRC=boolreview.c; LAST=13; MODES=gnu23 ;;
    boolneg) SRC=boolneg.c; LAST=6; MODES="c23 gnu23" ;;
    *) exit 2 ;;
esac
TAGS="gcc clang cc opt strict"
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
                if [[ $SRC != boolneg.c ]]; then
                link=0
                clang -no-pie "$obj" -o sample 2>> "$obj.log" || link=$?
                if [[ "$link" = 0 ]]; then
                    run=0
                    timeout 5 ./sample || run=$?
                fi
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
