# Checking the math builtin signatures

These are compile-only controls for [#6888](https://github.com/buster14a/buster/issues/6888)
and [#6889](https://github.com/buster14a/buster/issues/6889). No negative
case is linked or run. The [environment](../README.md) is Linux x86-64.
The modes are C17 with pedantic errors and GNU17. In each mode
the same outcomes hold.

## Existing names

[Six cases](mathArgBase/mathArgBase.c) · [60 results](mathArgBase/results.tsv)
at [5752ce0ab](https://github.com/buster14a/buster/commit/5752ce0abef52f8c0fc373474ddd4a66a6db0702)
· [Driver checksums](mathArgBase/hashes.txt)

* Case 1. All configurations reject the struct operand of the sqrt operation.
* Case 2. Passing a struct as the exponent to scalbn produces an object
  in both Buster drivers. The optimizer falls back. Strict optimization
  fails without a type diagnostic. Both references reject the argument.
* Case 3. Both references reject a double pointer as the frexp exponent
  output. All Buster configurations accept it, even with strict verification.
* Cases 4–6. Clang 23.1.4 rejects all conflicting declarations.
  GCC 16.2.0 warns and accepts. Buster accepts without diagnostics.

## Nine new signatures

[45 cases](mathdecl6876/mathdecl6876.c) · [450 results](mathdecl6876/results.tsv)
on [7b752d947](https://github.com/buster14a/buster/commit/7b752d947c48783bf66d2fd84b8297b3bc606493)
· [Driver checksums](mathdecl6876/hashes.txt)

In each group of five the first case declares and calls the right type,
the next two pass too few or too many arguments, the fourth is a conflicting
declaration and the fifth supplies an incompatible operand.

| Case group per mode | GCC | Clang | cc | opt | strict opt |
| --- | ---: | ---: | ---: | ---: | ---: |
| Correct, accepted | 9 | 9 | 9 | 9 | 9 |
| Wrong arity, rejected | 18 | 18 | 18 | 18 | 18 |
| Conflicting declaration, warned | 9 | 0 | 0 | 0 | 0 |
| Conflicting declaration, rejected | 0 | 9 | 0 | 0 | 0 |
| Incompatible operand, accepted | 0 | 0 | 9 | 9 | 3 |

The three accepted by strict opt use double pointers for the int output
of remquo, remquof and remquol. The other six cause optimizer fallback
and a strict failure. This does not satisfy the source diagnostic.
The two gaps also affect names present before #6876. Keep these records
separate from correct runtime and type results.

## Reproduction

In a fresh directory with one fixture, select the matching driver directory
as NEW, use the reference compilers in the environment record and choose
one of the two assignments. Run the Bash loop once per source.

```bash
SRC=mathArgBase.c
LAST=6
TAGS="gcc clang cc opt strict"
MODES="c17 gnu17"

SRC=mathdecl6876.c
LAST=45
TAGS="gcc clang cc opt strict"
MODES="c17 gnu17"
```

```bash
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
