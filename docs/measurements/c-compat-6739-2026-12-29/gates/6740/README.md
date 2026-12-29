# Dialect selection and C23 controls at 3fb216ac2

[Change for #6740](https://github.com/buster14a/buster/commit/3fb216ac298153e1469e522b064cc39c91980ad9) ·
[Gate output](wf_gates.log) · [Binary hashes](binary-sha256.txt) ·
[Baseline and reference profiles](baseline.tsv) · [Candidate profiles](dialects.tsv)

The change selects an edition, extension policy and environment. At this
head the drivers still lack substantial C23 behavior. In particular, both
emit code for [inferred auto](auto_one.c) that returns 1 on Linux x86-64.
The result must be 0 as on GCC 16.2.0 and Clang 23.1.4.

## Option and macro observations

[profile.c](profile.c) puts two sentinels, three standard macro values,
the presence of three other macros and the size of a string containing a
potential trigraph in a relocatable object. Missing version maps to 0.
A trigraph replacement gives size 2, otherwise 5. The first diagnostic
is recorded separately and excluded from comparisons.

At [ddd68523f](../../README.md), 28 of 64 invocations per driver failed
to select a profile. With the candidate, all 60 profiles through C23
per driver compiled and matched Clang’s observed data. For explicitly
selected profiles through C23 the data also agree with GCC. The default
uses GNU17 as with Clang. GCC defaults to GNU23. These observations cover
both hosted and freestanding compilation. They test no library behavior.

### Experimental C2y

Each driver still rejects four combinations of C2y and GNU2y with
hosted and freestanding environments. The references differ even on
`__STDC_VERSION__`, GCC reporting 202500L and Clang 202400L. Keep these
out of the C23 results.

## Language observations

[edition.c](edition.c) selects one case per translation unit.
[results.tsv](results.tsv) records compile, link, execution and diagnostics
for all 240 invocations. GCC and Clang ran every case successfully in both
modes. Each cell below applies to both Buster drivers. The ISO column uses
`-std=c23 -pedantic-errors`, the GNU column `-std=gnu23`. A pass requires a
successful link and run and only covers the specified use. For example
case 23 cannot tell whether an extra argument would be diagnosed.
The strict optimizer also passes every marked pass and refuses case 7.
The regular optimizer uses fallback for that case. No refusal counts
as coverage of a valid language construct.

| Case | Construct | ISO | GNU | Follow-up |
| ---: | --- | --- | --- | --- |
| 1 | `bool` declaration | refused | refused | [#6764](https://github.com/buster14a/buster/issues/6764) |
| 2 | `true` value | refused | refused | [#6764](https://github.com/buster14a/buster/issues/6764) |
| 3 | `false` value | refused | refused | [#6764](https://github.com/buster14a/buster/issues/6764) |
| 4 | `alignas` on a local | refused | refused | [#6764](https://github.com/buster14a/buster/issues/6764) |
| 5 | `alignof` on types | refused | refused | [#6764](https://github.com/buster14a/buster/issues/6764) |
| 6 | `thread_local` storage | refused | refused | [#6764](https://github.com/buster14a/buster/issues/6764) |
| 7 | `auto` inferred from `3L` | wrong size | wrong size | [#6763](https://github.com/buster14a/buster/issues/6763) |
| 8 | `constexpr` array bound | refused | refused | [#6771](https://github.com/buster14a/buster/issues/6771) |
| 9 | Binary constant | pass | pass | Extend controls |
| 10 | Digit separator | refused | refused | [#6766](https://github.com/buster14a/buster/issues/6766) |
| 11 | Signed `_BitInt(12)` | refused | refused | [#6767](https://github.com/buster14a/buster/issues/6767) |
| 12 | Unsigned `_BitInt(12)` | refused | refused | [#6767](https://github.com/buster14a/buster/issues/6767) |
| 13 | Fixed enum base | refused | refused | [#6770](https://github.com/buster14a/buster/issues/6770) |
| 14 | `typeof` on an expression | refused | pass | [#6765](https://github.com/buster14a/buster/issues/6765) |
| 15 | `typeof_unqual` drops `const` | refused | refused | [#6765](https://github.com/buster14a/buster/issues/6765) |
| 16 | C23 `[[nodiscard]]` syntax | refused | refused | [#6773](https://github.com/buster14a/buster/issues/6773) |
| 17 | Empty array initializer | pass | pass | Extend controls |
| 18 | Label before declaration | pass | pass | Extend controls |
| 19 | Label at block end | pass | pass | Extend controls |
| 20 | `static_assert` without a message | refused | refused | [#6764](https://github.com/buster14a/buster/issues/6764) |
| 21 | `nullptr` in pointer context | refused | refused | [#6772](https://github.com/buster14a/buster/issues/6772) |
| 22 | `u8` character constant | refused | refused | [#6769](https://github.com/buster14a/buster/issues/6769) |
| 23 | Function `answer()` called with no arguments | pass | pass | Extend controls |
| 24 | Ellipsis alone and one-argument `va_start` | refused | refused | [#6768](https://github.com/buster14a/buster/issues/6768) |

## Reproduction

All 16 gates passed on the candidate based on `5de6907c3`, including
QEMU and the sanitizers. Use a clean source export, pinned inputs and
the [same prerequisites](../6741/README.md) as the conditional suite.

```sh
clang -O2 -Wall -Wextra -Werror src/tests/compiler/gates.c -o ../wf_gates
../wf_gates --require-qemu --arch vector --inputs "$INPUTS" --tmp "$NEW" --keep-tmp
```

In a fresh directory with the C files from this record, set `BASE` to the
[baseline](../../README.md) binary directory, `NEW` to the candidate gate
output and `ORACLE` to GCC 16.2.0. Use the pinned Clang on PATH and Bash.
The initial controls came from DeepSeek job `261229-014640-11bc`. The
coordinator checked them against the references and both drivers.

```bash
profiles() {
    set -euo pipefail
    export LC_ALL=C
    printf 'driver\toptions\texit\tstd\tversion\thosted\tstrict\tunix\tlinux\tstring_size\tfirst_diagnostic\n' > "$TABLE"
    for tag in $TAGS; do
        case "$tag" in
            gcc) args=("$ORACLE") ;;
            clang) args=(clang) ;;
            cc) args=("$BASE/buster-cc") ;;
            opt) args=("$BASE/buster-opt" -O2) ;;
            new-cc) args=("$NEW/buster-cc") ;;
            new-opt) args=("$NEW/buster-opt" -O2) ;;
        esac
        for mode in default ansi c89 c90 iso9899:1990 gnu89 gnu90 iso9899:199409 c99 c9x iso9899:1999 iso9899:199x gnu99 gnu9x c11 c1x iso9899:2011 gnu11 gnu1x c17 c18 iso9899:2017 iso9899:2018 gnu17 gnu18 c23 c2x iso9899:2024 gnu23 gnu2x c2y gnu2y; do
            flags=()
            case "$mode" in
                default) ;;
                ansi) flags=(-ansi) ;;
                *) flags=("-std=$mode") ;;
            esac
            for flag in -fhosted -ffreestanding; do
                rc=0
                "${args[@]}" "${flags[@]}" "$flag" -c profile.c -o profile.o > run.log 2>&1 || rc=$?
                obs=$'-\t-\t-\t-\t-\t-\t-'
                if [[ "$rc" = 0 ]]; then
                    objcopy -O binary --only-section=.data profile.o values
                    obs=$(od -An -v -tu4 values | xargs | awk 'NF != 9 || $1 != 97 || $9 != 98 {exit 1} {OFS="\t"; print $2,$3,$4,$5,$6,$7,$8}')
                fi
                msg=$(head -1 run.log | tr '\t' ' ')
                options=("${flags[@]}" "$flag")
                printf '%s\t%s\t%d\t%s\t%s\n' "$tag" "${options[*]}" "$rc" "$obs" "${msg:--}" >> "$TABLE"
            done
        done
    done
}
TAGS="gcc clang cc opt" TABLE=baseline.tsv profiles
TAGS="new-cc new-opt" TABLE=dialects.tsv profiles

SRC=edition.c
LAST=24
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
