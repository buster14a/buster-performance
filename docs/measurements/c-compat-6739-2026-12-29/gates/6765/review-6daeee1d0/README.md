# Type operator review on 6daeee1d0

[Source](https://github.com/buster14a/buster/commit/6daeee1d0fcaaeb3742699a965ad7f87d5a98784)
· [Original](../README.md) · [16 gates](wf_gates.log) · [Binaries](binary-sha256.txt).
The Linux x86-64 run used `wf_gates --require-qemu --arch vector --inputs "$INPUTS"`
with the [pinned compilers](../../../README.md). There are 1,295 observations here.

## Review cases

* [Variable size](tyeffect/tyeffect.c) · [Before](before/tyeffect/results.tsv)
  · [After](tyeffect/results.tsv). Read the run column as an evaluation count.
  Case 8 and 12 also add ten on a size error. In C23 and GNU23 the original drivers
  returned zero for 1–10, then refused 11–12. For 1–4 and 8 both oracles returned
  one. In 9 (conditional) GCC returned one and Clang two. Now both Buster drivers
  return zero in 5–7 and refuse all other cases, including the short-circuit
  case 10. Strict optimization refuses all twelve. The silent loss of effects
  is fixed in these examples. Evaluated variably modified operands and case 10
  remain unsupported under #6227.
* [Invalid specifiers and operands](tyinvalid/tyinvalid.c) · [Before](before/tyinvalid/results.tsv)
  · [After](tyinvalid/results.tsv). Both references rejected all twelve in both
  modes. Each normal Buster driver previously accepted eleven and strict
  optimization ten. All 120 compile-only checks now reject the invalid input.
* [Header replay](tyheader/) · [Before](before/tyheader/results.tsv)
  · [After](tyheader/results.tsv). The 140 observations are identical. These
  controls did not reproduce a Buster failure even before the fix. Clang
  diagnoses keyword macros with `-std=c23 -pedantic-errors`, affecting 14
  per-unit records across single and batched commands. Inspect the new
  `wf_test_c23_typeof_isolation` coverage and replay paths for the metadata
  change. An empty first diagnostic field is encoded as a dash.
* [Independent GNU17 comparison](T2/tyeffectgnu.c) · [60 observations](T2/results.tsv)
  · [Binaries](T2/sums.txt). On [#6694 at 7eaa6cde4](https://github.com/buster14a/buster/commit/7eaa6cde4053bbcc268fcb9f595bb1e2d252146f)
  both drivers agree with GCC on all twelve cases using `__typeof__`.
  Cases 1 and 3 coincide after the spelling change. Clang again returns two
  for 9. Strict optimization refuses all twelve. This is separate evidence
  for the GNU spelling. A merged tree needs a new C23 run.

The [160 focused checks](ctypeof/results.tsv) all pass. In the
[240 edition checks](edition/results.tsv), each Buster configuration passes
7 of 24 in both modes. The [75 macro controls](macrobranches/results.tsv)
include the outstanding forwarding gap in 2–5 (#6634). The first six columns
of each suite agree with the original head.

## Reproduction

Use fresh working directories, set NEW to the applicable build directory,
and use the compiler paths from the original run. Repeat the three existing
suites with the commands in [the parent report](../README.md). Run each
block below from the corresponding source directory.

```bash
SRC=tyeffect.c
LAST=12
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

For the independent GNU17 comparison, replace the first four lines above with

```bash
SRC=tyeffectgnu.c
LAST=12
TAGS="gcc clang cc opt strict"
MODES="gnu17"
```

```bash
SRC=tyinvalid.c
LAST=12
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
            else
                test ! -f "$obj"
            fi
            details=$(tr '\t' ' ' < "$obj.log" | paste -sd '|' -)
            printf '%s\t%s\t%s\t%d\t%s\t%s\t%s\n' "$k" "$tag" "$mode" "$compile" "$link" "$run" "${details:--}" >> results.tsv
        done
    done
done
```

```bash
set -euo pipefail
export LC_ALL=C
cat > grouped.h <<'END'
#ifndef TY_TEST_SEEN
#define TY_TEST_SEEN
#define typeof_unqual(x) long
#endif
END
cat > single.h <<'END'
#define typeof_unqual
END
cat > first.c <<'END'
#if SET == 1
#include "grouped.h"
#else
#include "single.h"
#endif
int f(void) { return 0; }
END
cat > second.c <<'END'
#define WRAP(x) typeof_unqual(x)
#define WRAP_LONG typeof_unqual long
#if SET == 1
#include "grouped.h"
#else
#include "single.h"
#endif
int main(void)
{
    int seed = 0;
#if SET == 1
    WRAP(seed) value = seed;
#else
    WRAP_LONG value = seed;
#endif
    return sizeof value != sizeof(long);
}
END
cat > third.c <<'END'
int main(void)
{
    const int seed = 0;
    typeof_unqual(seed) value = seed;
    value = 2;
    return sizeof value != sizeof(int) || value != 2;
}
END
printf 'set\torder\tmode\tdriver\tcompile\tunit\tlink\trun\tdiagnostic\n' > results.tsv
for k in 1 2;do
for order in single forward reverse sandwich;do
  case $order in
    single) sources=(second.c);;
    forward) sources=(first.c second.c third.c);;
    reverse) sources=(second.c first.c third.c);;
    sandwich) sources=(first.c third.c second.c);;
  esac
  for mode in c23 gnu23;do
    flags=(-std=$mode -DSET=$k)
    if [[ $mode == c23 ]];then flags+=(-pedantic-errors);fi
    for drv in gcc clang cc opt strict;do
      case $drv in
        gcc) args=("$ORACLE" -O2);;
        clang) args=(clang -O2);;
        cc) args=("$NEW/buster-cc");;
        opt) args=("$NEW/buster-opt" -O2 --opt-list --opt-verify);;
        strict) args=("$NEW/buster-opt" -O2 --opt-strict --opt-list --opt-verify);;
      esac
      path="$k.$order.$mode.$drv"
      mkdir "$path"
      rc=0
      "${args[@]}" "${flags[@]}" -c "${sources[@]}" > "$path/log" 2>&1 || rc=$?
      for unit in second third;do
        if [[ $order == single && $unit == third ]];then continue;fi
        link=-;run=-
        if test -s "$unit.o";then
          link=0
          clang -no-pie "$unit.o" -o sample 2>> "$path/log" || link=$?
          if test "$link" = 0; then run=0;timeout 5 ./sample || run=$?;fi
        fi
        printf '%d\t%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s\n' "$k" "$order" "$mode" "$drv" "$rc" "$unit" "$link" "$run" "$(head -1 "$path/log"|tr '\t' ' ')" >> results.tsv
      done
      for obj in first.o second.o third.o;do if test -e "$obj";then mv "$obj" "$path/";fi;done
    done
  done
done
done
awk -F '\t' 'NR>1&&($5!=0||$8!="0"){k=$1" "$2" "$4" "$6" "$8;a[k]++} END{for(i in a)print i,a[i]}' results.tsv|sort
sed -i 's/\t$/\t-/' results.tsv
```
