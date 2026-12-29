# C11 public atomic API at ddd68523f

[Independent cases](atomics.c) · [340 results](results.tsv) ·
[Pointer step](step/step.c) · [40 step results](step/results.tsv) ·
[Source and pins](../../README.md) · [Tracking issue](https://github.com/buster14a/buster/issues/5565)

Each cell shows the result in both ISO C11 with pedantic errors and GNU17.
Both modes give identical verdicts here. Only the memory order constants
and `kill_dependency` pass in Buster. Successful inclusion of `stdatomic.h`
does not guarantee that the expanded operations are usable.

| Case | Primary check | GCC | Clang | buster-cc | buster-opt -O2 | Strict optimizer |
| ---: | --- | --- | --- | --- | --- | --- |
| 1 | `atomic typedefs, load types and values` | pass | pass | refused | refused | refused |
| 2 | `memory_order constants` | pass | pass | pass | pass | pass |
| 3 | `ATOMIC_*_LOCK_FREE range` | pass | pass | refused | refused | refused |
| 4 | `ATOMIC_VAR_INIT and load` | pass | pass | refused | refused | refused |
| 5 | `ATOMIC_FLAG_INIT and operations` | pass | pass | refused | refused | refused |
| 6 | `atomic_init` | pass | pass | refused | refused | refused |
| 7 | `atomic_is_lock_free on int` | pass | pass | refused | refused | refused |
| 8 | `atomic_store` | pass | pass | refused | refused | refused |
| 9 | `atomic_store_explicit` | pass | pass | refused | refused | refused |
| 10 | `atomic_load` | pass | pass | refused | refused | refused |
| 11 | `atomic_load_explicit` | pass | pass | refused | refused | refused |
| 12 | `atomic_exchange` | pass | pass | refused | refused | refused |
| 13 | `atomic_exchange_explicit` | pass | pass | refused | refused | refused |
| 14 | `atomic_compare_exchange_strong` | pass | pass | refused | refused | refused |
| 15 | `atomic_compare_exchange_strong_explicit` | pass | pass | refused | refused | refused |
| 16 | `atomic_compare_exchange_weak` | pass | pass | refused | refused | refused |
| 17 | `atomic_compare_exchange_weak_explicit` | pass | pass | refused | refused | refused |
| 18 | `atomic_fetch_add` | step | pass | refused | refused | refused |
| 19 | `atomic_fetch_add_explicit` | step | pass | refused | refused | refused |
| 20 | `atomic_fetch_sub` | step | pass | refused | refused | refused |
| 21 | `atomic_fetch_sub_explicit` | step | pass | refused | refused | refused |
| 22 | `atomic_fetch_or` | pass | pass | refused | refused | refused |
| 23 | `atomic_fetch_or_explicit` | pass | pass | refused | refused | refused |
| 24 | `atomic_fetch_xor` | pass | pass | refused | refused | refused |
| 25 | `atomic_fetch_xor_explicit` | pass | pass | refused | refused | refused |
| 26 | `atomic_fetch_and` | pass | pass | refused | refused | refused |
| 27 | `atomic_fetch_and_explicit` | pass | pass | refused | refused | refused |
| 28 | `atomic_flag_test_and_set` | pass | pass | refused | refused | refused |
| 29 | `atomic_flag_test_and_set_explicit` | pass | pass | refused | refused | refused |
| 30 | `atomic_flag_clear` | pass | pass | refused | refused | refused |
| 31 | `atomic_flag_clear_explicit` | pass | pass | refused | refused | refused |
| 32 | `atomic_thread_fence` | pass | pass | refused | refused | refused |
| 33 | `atomic_signal_fence` | pass | pass | refused | refused | refused |
| 34 | `kill_dependency` | pass | pass | pass | pass | pass |

Inspect the first failing prerequisite before attributing a failure to
the named operation. For example, `__c11_atomic_init` blocks many later
calls. The flag test needs exchange and the lock-free constants need
the matching Clang predefines. These controls are single-threaded. They
test selected values, types, return-old semantics, successful and failed
comparisons and valid order combinations. A weak comparison permits
spurious failure. They cannot establish ordering across threads, absence
of data races in other programs, or every width and alignment.

## Why GCC has four step results

C11 and C23 draft clause 7.17.7.5 covers the public fetch-and-modify
functions. The add and subtract controls expect pointer arithmetic in
elements. The [smaller step test](step/step.c) uses a displacement of two
on an atomic pointer to a four-byte int. It checks the returned pointer,
then uses the integer representation of the loaded address to measure
the displacement without dereferencing it. Cases 1 and 2 add, 3 and 4
subtract. Even cases request relaxed ordering. Exit 0 means eight bytes,
2 means two bytes, 1 means an unexpected old pointer and 3 a different
displacement.

Clang 23.1.4 returns 0 in all eight combinations. GCC 16.2.0 returns 2.
Its header routes these functions to the GNU `__atomic_fetch_*` family,
for which GCC [documents byte offsets](https://github.com/gcc-mirror/gcc/blob/78d4ac73dd/gcc/doc/extend.texi#L17317-L17329).
Preserve the distinction with the public C operations when lowering.
Both Buster drivers reject the Clang atomic builtins on this source pin.
No single vendor is the oracle for every context.

## Reproduction

The initial source came from DeepSeek job `261229-020416-4bbc`, which
reached its time limit. The coordinator reviewed the cases, limited
the additional character and integer headers to case 1, wrote the
separate pointer measurement and ran all five configurations.

Use separate fresh directories. Set `NEW` to the [baseline](../../README.md)
binary directory, `ORACLE` to GCC 16.2.0 and put Clang 23.1.4 on PATH.
Run the loop with one block of settings at a time and the corresponding
C source in the current directory.

```bash
SRC=atomics.c
LAST=34
TAGS="gcc clang cc opt strict"
MODES="c11 gnu17"
```

```bash
SRC=step.c
LAST=4
TAGS="gcc clang cc opt strict"
MODES="c11 gnu17"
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
