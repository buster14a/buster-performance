# Objects, macros and the public atomic interface

[0bbee4378](https://github.com/buster14a/buster/commit/0bbee437848108b0f3b250adde99035ecbfb3c15)
· [Driver hashes](hashes.txt) · [Environment](../README.md).

The C90, C99 and C17 suites use the ISO modes with pedantic errors and
the corresponding GNU modes separately. Every suite has 16 cases run on
GCC 16.2.0, Clang 23.1.4, both Buster drivers and strict optimization.
All 704 reference tests pass.

| Source | Cases and results | Dialects | Initial draft |
| --- | ---: | --- | --- |
| [cstr90](cstr90/cstr90.c) | [16](cstr90/results.tsv) | c90 gnu90 | 261229-090251-29ca |
| [cdesign99](cdesign99/cdesign99.c) | [16](cdesign99/results.tsv) | c99 gnu99 | 261229-093549-e6e3 |
| [cvarargs99](cvarargs99/cvarargs99.c) | [16](cvarargs99/results.tsv) | c99 gnu99 | 261229-093554-dfbb |
| [crestrict99](crestrict99/crestrict99.c) | [16](crestrict99/results.tsv) | c99 gnu99 | 261229-093559-65c3 |
| [cabs17](cabs17/cabs17.c) | [16](cabs17/results.tsv) | c17 gnu17 | 261229-085142-4e3a |
| [cptrdiff17](cptrdiff17/cptrdiff17.c) | [16](cptrdiff17/results.tsv) | c17 gnu17 | 261229-085148-4b9f |
| [ccond17](ccond17/ccond17.c) | [16](ccond17/results.tsv) | c17 gnu17 | 261229-090236-b505 |
| [cstorage17](cstorage17/cstorage17.c) | [16](cstorage17/results.tsv) | c17 gnu17 | 261229-090241-6a94 |
| [ccompatible17](ccompatible17/ccompatible17.c) | [16](ccompatible17/results.tsv) | c17 gnu17 | 261229-090246-4671 |
| [cstdatomic17](cstdatomic17/cstdatomic17.c) | [16](cstdatomic17/results.tsv) | c17 gnu17 | 261229-085137-6a44 |
| [catomicdecl17](catomicdecl17/catomicdecl17.c) | [16](catomicdecl17/results.tsv) | c17 gnu17 | coordinator |

The first nine suites pass all 1,440 observations. They cover C90
string literals, C99 designators, variadic preprocessing and restrict,
then integer absolute value builtins, pointer differences, preprocessing
conditions, linkage, storage duration and composite types.

In the last two suites, the references pass 128/128. Neither Buster
driver compiles any of the 16 cases per suite and mode. Strict opt also
refuses all of them. Of 96 Buster translations of cstdatomic17, 88 report
a missing `__c11_atomic_init`. In cases 1 and 2, opt and strict opt
instead report `__c11_atomic_load` first in both modes. In catomicdecl17
an ordinary declaration initializer lets the same cases reach missing
load, store, exchange, bitwise fetch and strong compare-exchange operations.
These files are single-threaded language tests. They do not measure memory
ordering between threads. Keep this public interface separate from direct
GNU operations when tracking [#5565](https://github.com/buster14a/buster/issues/5565).

## Reproduction

The numbered drafts were prepared by DeepSeek Flash. The declarator
initialization variant derives from cstdatomic17. Set NEW to the directory
with the two Buster drivers, ORACLE to GCC and put the pinned Clang on
PATH. Use a fresh directory, SRC and the table's mode pair per suite.

```bash
SRC=cstr90.c
LAST=16
TAGS="gcc clang cc opt strict"
MODES="c90 gnu90"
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
