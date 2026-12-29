# Hosted and freestanding compilation

[Selector source](https://github.com/buster14a/buster/commit/b42ba9848ec26a7eb366af3eaec2702ee474122c)
· [Toolchain and environment](../README.md)
· [Binaries and gates](https://github.com/buster14a/buster-performance/tree/490f0f4fd7/docs/measurements/c-compat-6739-2026-12-29/gates/6740/t2-b42ba9848).

GCC 16.2.0, Clang 23.1.4 and both Buster drivers compile the same
source in each pair with `-fhosted` or `-ffreestanding`. The latter
selects a translation environment. A check inside every test requires
`__STDC_HOSTED__` to equal the selected setting. Each generated
object is linked with Clang and executed using the Linux x86-64 host
startup. This tests the language and header portion of freestanding
compilation. It leaves boot, alternative startup, absence of runtime
dependencies and freestanding linking open.

## Header examples

The 640 retained examples are 32 individual cases in two environments,
two language modes and five configurations, including strict optimization.
ISO uses pedantic errors. The last column gives the number of cases
passing for each Buster configuration per mode and environment.

| Source | Hosted | Freestanding | Modes | Pass |
|---|---|---|---|---:|
| [Nine C11 headers](cfreestand11-b42b/cfreestand11.c) | [160](cfreestand11-b42b/hosted.tsv) | [160](cfreestand11-b42b/freestanding.tsv) | C11, GNU11 | 15/16 |
| [C17 limits and types](cfreelib17-b42bv2/cfreelib17.c) | [160](cfreelib17-b42bv2/hosted.tsv) | [160](cfreelib17-b42bv2/freestanding.tsv) | C17, GNU17 | 16/16 |

Both reference compilers pass all retained cases. Case 1 in the C11
suite needs `FLT_ROUNDS`. Both Buster drivers diagnose unknown
`__builtin_flt_rounds`, also under strict optimization. See
[#6882](https://github.com/buster14a/buster/issues/6882). The C11
examples include limits, alternative operators, alignment, padding,
variable argument promotions, copying a va_list, Boolean and noreturn
spellings and the header set together. The C17 cases check offsets,
alignment, promoted macro types, limits inside preprocessing conditions,
pointer-sized types and wide characters.

## Reference difference in fast integer types

The initial [C17 file](cfreelib17-b42b/cfreelib17.c) assumed 8-byte
`int_fast16_t` and `int_fast32_t` and their matching limit types.
Both names designate implementation choices. Cases 11 and 12 fail on
Clang and both Buster drivers only in the freestanding mode. Retain the
320 original rows ([hosted](cfreelib17-b42b/hosted.tsv),
[freestanding](cfreelib17-b42b/freestanding.tsv)) outside the pass
denominator. The corrected file tests the required minimum ranges
and promoted types of the selected implementation.

[Report source](widths.c) and [20 measurements](widths.tsv) record
the actual widths and bounds in both C17 modes. The report calls the
host's printf for observation after compiling the source in each mode.

| Configuration | Hosted 16 / 32 bytes | Freestanding 16 / 32 bytes |
|---|---|---|
| GCC | 8 / 8 | 8 / 8 |
| Clang | 8 / 8 | 2 / 4 |
| buster-cc | 8 / 8 | 2 / 4 |
| buster-opt with or without strict optimization | 8 / 8 | 2 / 4 |

## Reproduction

Set NEW to the absolute driver directory, ORACLE to GCC and put the
pinned Clang on PATH. Use a fresh directory per source and environment.
Use the C11 assignments below, changing SRC to cfreelib17.c and MODES
to `"c17 gnu17"` for C17. For the other environment use
`ENVIRONMENT=freestanding` and `EXPECTED=0`.

```bash
ENVIRONMENT=hosted
EXPECTED=1
SRC=cfreestand11.c
LAST=16
TAGS="gcc clang cc opt strict"
MODES="c11 gnu11"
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
            flags=("-f$ENVIRONMENT" "-DEXPECTED_HOSTED=$EXPECTED" "-std=$mode" "-DBUSTER_CASE=$k")
            if [[ "$mode" == c* ]]; then flags+=(-pedantic-errors); fi
            obj=$k.$tag.$mode.o
            compile=0
            link=-
            run=-
            "${args[@]}" "${flags[@]}" -c "$SRC" -o "$obj" > "$obj.log" 2>&1 || compile=$?
            if [[ "$compile" = 0 ]]; then
                test -s "$obj"
                link=0
                clang -no-pie "$obj" -lm -o sample 2>> "$obj.log" || link=$?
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

For the independent width report, start in a directory with widths.c.

```bash
set -euo pipefail
printf 'driver\tstd\tenvironment\tfast16_bytes\tfast32_bytes\tmin16\tmin32\tmax16\tmax32\tunsigned16\tunsigned32\n' > widths.tsv
# Set NEW as above.
for tag in gcc clang cc opt strict;do
    case "$tag" in
        gcc) args=("$ORACLE" -O2);;
        clang) args=(clang -O2);;
        cc) args=("$NEW/buster-cc");;
        opt) args=("$NEW/buster-opt" -O2 --opt-list --opt-verify);;
        strict) args=("$NEW/buster-opt" -O2 --opt-list --opt-verify --opt-strict);;
    esac
    for m in c17 gnu17;do
        flags=("-std=$m")
        if test "$m" = c17;then flags+=(-pedantic-errors);fi
        for e in hosted freestanding;do
            "${args[@]}" "${flags[@]}" -f"$e" -c widths.c -o "$tag-$m-$e.o" > "$tag-$m-$e.log" 2>&1
            clang -no-pie "$tag-$m-$e.o" -o sample
            printf '%s\t%s\t%s\t' "$tag" "$m" "$e" >> widths.tsv
            ./sample >> widths.tsv
        done
    done
done
wc -l widths.tsv
cut -f3- widths.tsv|sort -u
```

DeepSeek V4.1 Flash sessions 261229-101553-21f4 and 261229-102242-c45b
provided initial C11 and C17 examples. The coordinator added the hosted
conditions, corrected the C17 assumptions and ran the measurements.
