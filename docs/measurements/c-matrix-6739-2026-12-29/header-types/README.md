# Which x86 header names are visible and correctly typed?

[Main at 9484ea1fc](https://github.com/buster14a/buster/commit/9484ea1fca1580fad62047b2f4e4bd0fb643bb53)
· [Driver hashes](small/9484/sums.txt)
· [Pinned header sources and declaration lists](https://github.com/buster14a/buster-performance/tree/df5c8fbe9f/docs/measurements/c-compat-6739-2026-12-29/headers)
· [Per-name index](../index/README.md)

All measurements use Linux x86-64, GCC 16.2.0 and Clang 23.1.4.
The two Buster drivers use the pinned Clang resource directory.
The translation units include `<x86intrin.h>` followed by `<cpuid.h>`.
No generated probe calls any of the intrinsics. No ISA, ABI or instruction
selection credit follows from these compile-only results.

## Macro visibility

Each cell in [macros.tsv](macros/macros.tsv) records an actual
`#ifdef` observation. The [20 translations](macros/runs.tsv) cover 7,897
distinct names in each of C17 with pedantic errors and GNU17, hosted and
freestanding. The same 2,326 macros are visible in every Clang, cc, opt
and strict opt profile. GCC exposes 242 at -O2 in each profile.
The original inventory describes header forms. A name can be a function,
an object-like alias, a function-like macro or both a function and a macro.
Among Clang's positives, 104 names occur as object-like macros outside the
function and function-like list in that configuration, including
`_andn_u32`. GCC has one such positive and 12 names with both forms.
The 157,940 bits measure visible macros only. Zero does not exclude
a declaration.

## Clang function declarations in hosted GNU17

Each row refers to its physical line in the pinned
[clang-fns.tsv](https://github.com/buster14a/buster-performance/blob/df5c8fbe9f/docs/measurements/c-compat-6739-2026-12-29/headers/O2/clang-fns.tsv).
The expected type comes from that row. The three bits in `status` check
the size of an address of the function, compatibility of its function
type with the expected type via `__builtin_types_compatible_p`, and the
corresponding pointer type via `_Generic`. A successful match requires
`111`. A translation failure is bisected to a single name and recorded
as R with the first diagnostic. The group number is a partition for
testing. It does not assert ISA prerequisites.

| Driver | All three true | Refused | Total |
| --- | ---: | ---: | ---: |
| [Clang 23.1.4](declarations/clang.tsv) | 5,390 | 9 | 5,399 |
| [buster-cc](declarations/cc.tsv) | 4,357 | 1,042 | 5,399 |
| [buster-opt -O2](declarations/opt.tsv) | 4,357 | 1,042 | 5,399 |

The Buster reports agree row for row. In both, 764 refusals start with
`_Float16` (#6814), 273 with `__bf16` (#6872) and five with undeclared
names. Trace `_encls_u32`, `_enclu_u32`, `_enclv_u32`, `_hreset` and
`_pconfig_u32` to their actual header guards and target support before
changing any feature macro. The nine Clang errors require direct calls to
`_mm_sfence`, `_mm_getcsr`, `_mm_setcsr`, `_mm_clflush`, `_mm_lfence`,
`_mm_mfence`, `_mm_pause`, `_m_prefetch` and `_m_prefetchw`.
Buster accepts the type probes for all nine. Direct calls, constant
evaluation, lowering and negative immediate constraints remain separate.

## Smaller controls

[tyheader.c](small/tyheader.c) checks a local function and `__bsrd` in
three contexts. Form 1 is a static initializer, form 2 a static assertion
and form 3 a normal return expression. There are eight cases per form.
Only listings for main and diagnostic lines are retained. The other
inline functions from the headers are omitted. GCC and Clang return
zero in all 48 cases at both snapshots.

| Revision | cc correct / wrong / refused | opt correct / wrong / refused | Strict opt correct / wrong / refused |
| --- | ---: | ---: | ---: |
| [a971d14ad](small/a971/results.tsv) | 30 / 12 / 6 | 34 / 8 / 6 | 24 / 8 / 16 |
| [9484ea1fc](small/9484/results.tsv) | 48 / 0 / 0 | 48 / 0 / 0 | 38 / 0 / 10 |

The earlier [main build](https://github.com/buster14a/buster/commit/a971d14adec5365b542b705a0b7edf84895f039e)
has [separate hashes](small/a971/sums.txt). The snapshot comparison alone
does not identify the commit responsible. The remaining ten strict refusals
are the five type-compatibility expressions in form 3 with and without
the headers.

The [function-type cases](cfncompat/cfncompat.c) use two generic selections
and 14 function or pointer comparisons. The [selector alone](cfncompat/selector/results.tsv)
at [5dbde77e6](https://github.com/buster14a/buster-performance/tree/0e0a5fe92b/docs/measurements/c-compat-6739-2026-12-29/gates/6740/review-5dbde77e6)
passes 2/16 per mode in both drivers. [Main at 9484ea1fc](cfncompat/results.tsv)
passes 16/16, with 14 O0 fallbacks per mode. Strict optimization passes
2/16. #6871 tracks the B1 gap. GCC and Clang pass all cases.

The [scalar bfloat probe](bfscalar/bfscalar.c) checks size, alignment and
a volatile conversion. [All four reference runs](bfscalar/results.tsv)
return zero. Both Buster drivers reject the type. The [GNU17 references](bfscalar/undefined.txt)
use different helper calls. GCC references both `__extendbfsf2` and
`__truncsfbf2`, Clang only the latter.

## Reproduce

Use the [build procedure](../observations/README.md) at the named revision.
Set `ORACLE` to the staged GCC driver, `NEW` to the directory containing
the two Buster programs, and `PERF` to the root of the pinned data
record containing `headers`. Use a fresh directory, [emit.c](emit.c) and
the shell snippets here. The binary data check verifies the sentinels,
the exact byte count and that every answer is zero or one.

```bash
set -euo pipefail
export LC_ALL=C
clang -std=c17 -O2 -Wall -Wextra -Werror -pedantic-errors emit.c -o emit
choose_compiler()
{
    case $tag in
        gcc) tool=("$ORACLE" -O2);;
        clang) tool=(clang -O2);;
        cc) tool=("$NEW/buster-cc");;
        opt) tool=("$NEW/buster-opt" -O2 --opt-list --opt-verify);;
        strict) tool=("$NEW/buster-opt" -O2 --opt-list --opt-verify --opt-strict);;
    esac
}
read_answers()
{
    objcopy -O binary --only-section=.data sample.o out.bin
    od -An -v -tu1 out.bin | awk '{for(i=1;i<=NF;i++)print $i}' | awk -v rows="$n" -v width="$width" '
        NR==1 {if($1!=97)exit 1;next}
        NR==rows*width+2 {if($1!=98)exit 1;next}
        $1!=0&&$1!=1{exit 1}
        {v=v $1;if((NR-1)%width==0){print v;v=""}}
        END{if(NR!=rows*width+2)exit 1}' > obs
    paste keys obs | awk -v tag="$tag" -v batch="$batch" -v group="$grp" 'BEGIN{OFS="\t"}{print tag,group,$1,$2,$3,$4,batch,"-"}' >> "$out"
}
sample_run()
{
    local grp=$1 first=$2 last=$3
    local n=$((last-first+1))
    local batch="$first-$last"
    local status=0
    ./emit "$kind" "$grp" "$first" "$last" < "$input" > sample.c
    test "$(wc -l < keys)" = "$n"
    timeout 40 "${tool[@]}" "${opts[@]}" -c sample.c -o sample.o > sample.log 2>&1 || status=$?
    if (( status==0 ));then
        read_answers
    elif (( status==1 && n>1 ));then
        local mid=$(((first+last)/2))
        sample_run "$grp" "$first" "$mid"
        sample_run "$grp" "$((mid+1))" "$last"
    elif (( status==1 && n==1 ));then
        local msg
        msg=$(awk '/error:/{gsub(/\t/," ");print substr($0,1,230);exit}' sample.log)
        if test -z "$msg";then head -3 sample.log;exit 1;fi
        printf '%s\t%s\t%s\tR\t%s\t%s\n' "$tag" "$grp" "$(cat keys)" "$batch" "$msg" >> "$out"
    else
        echo "unexpected status $status: $tag $grp $batch"
        head -3 sample.log
        exit 1
    fi
}
measure_signatures()
{
    kind=4; width=3;input="$PERF/headers/O2/clang-fns.tsv"
    opts=(-std=gnu17 -fhosted)
    for tag in $drivers;do
        choose_compiler
        out=$tag.tsv
        printf 'driver\tgroup\tindex\tline\tname\tstatus\tbatch\tdiagnostic\n' > "$out"
        for grp in $groups;do
            case $grp in 0) rows=4323;;1) rows=764;;2) rows=273;;3) rows=39;;esac
            for ((i=1;i<=rows;i+=256));do
                last=$((i+255)); if ((last>rows));then last=$rows;fi
                sample_run "$grp" "$i" "$last"
            done
            echo "$tag $grp $(wc -l < "$out")"
        done
        tail -n +2 "$out"|cut -f6|sort|uniq -c
    done
}
drivers="clang cc opt"
groups="0 3 2 1"
measure_signatures
kind=0; width=1
input="$PERF/headers/surface.tsv"
printf 'driver\tmode\tenvironment\texit\tpositive\tfirst_diagnostic\n' > runs.tsv
for tag in gcc clang cc opt strict;do
    choose_compiler
    for mode in c17 gnu17;do
      for env in hosted freestanding;do
        opts=("-std=$mode" "-f$env")
        if [[ $mode == c17 ]];then opts+=(-pedantic-errors);fi
        out=$tag.$mode.$env.tsv
        ./emit "$kind" 0 1 7897 < "$input" > sample.c
        rc=0; n=7897; batch=1-7897; grp=0
        timeout 40 "${tool[@]}" "${opts[@]}" -c sample.c -o sample.o > sample.log 2>&1 || rc=$?
        if ((rc==0));then
            : > "$out"
            read_answers
            yes=$(grep -c '^1$' obs || :)
            test "$(wc -l < "$out")" -eq 7897
            cut -f6 "$out" > "$out.col"
        elif ((rc==1));then
            yes=-
            sed 's/.*/-/' keys > "$out.col"
        else exit 1;fi
        msg=$(awk '/error:/{gsub(/\t/," ");print substr($0,1,160);exit}' sample.log)
        printf '%s\t%s\t%s\t%s\t%s\t%s\n' "$tag" "$mode" "$env" "$rc" "$yes" "${msg:--}" >> runs.tsv
      done
    done
done
cols=()
for f in *.tsv.col;do cols+=("$f");done
(
    printf 'name'
    for f in "${cols[@]}";do printf '\t%s' "${f%.tsv.col}";done
    printf '\n'
    paste <(cut -f3 keys) "${cols[@]}"
) > macros.tsv
wc -lc macros.tsv
cut -f1,2,3,4,5 runs.tsv
```

For the small header comparison run this block in a fresh directory with
`tyheader.c` at each of the two main revisions.

```bash
SRC=tyheader.c
LAST=8
TAGS="gcc clang cc opt strict"
MODES="gnu17"
for h in 0 1;do for form in 1 2 3;do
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
            flags=("-DTEST_HEADER=$h" "-DFORM=$form" "-std=$mode" "-DBUSTER_CASE=$k")
            if [[ "$mode" == c* ]]; then flags+=(-pedantic-errors); fi
            obj=$h.$form.$k.$tag.$mode.o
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
            details=$(awk '!/^wf_opt_fn:/ || / main /{gsub(/\t/," ");print}' "$obj.log" | paste -sd '|' -)
            printf '%s\t%s\t%s\t%d\t%s\t%s\t%s\n' "$k" "$tag" "$mode" "$compile" "$link" "$run" "${details:--}" >> results.tsv
        done
    done
done
mv results.tsv "results-$h-$form.tsv"
done; done
printf "header\tform\tcase\tdriver\tmode\tcompile\tlink\trun\tmessages\n" > results.tsv
for file in results-*.tsv;do h=${file:8:1}; form=${file:10:1}; awk -v h=$h -v form=$form 'NR>1{print h "\t" form "\t" $0}' "$file" >> results.tsv;done
```

Run the following separately in each of the other fixture directories
with a fresh copy of the source. Save `nm -u 1.*.gnu17.o` for the
bfloat case.

```bash
SRC=cfncompat.c
LAST=16
TAGS="gcc clang cc opt strict"
MODES="c17 gnu17"
if [[ -f bfscalar.c ]];then SRC=bfscalar.c; LAST=1; fi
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
