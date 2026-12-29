# Boolean width in compiler macros and the public header

[7ee5d1918](https://github.com/buster14a/buster/commit/7ee5d1918a60fa4c5f5c9768359fe5ec5ddb7fb7)
· [16 gates](wf_gates.log) · [Hashes](binary-sha256.txt) · [Source](widths.c).

The target has a one-bit value representation for `_Bool`. Appending
`__BOOL_WIDTH__ 1` after the existing compiler definitions lets the pinned
Clang header expose C23 `BOOL_WIDTH`. No dialect option changes here.
The [exact module check](7ee5d1918-exact.log) has four findings already
present on the parent. [Comparing the correction from #6883](7ee5d1918-combined.log)
removes all four. Newer main also needs the separate #6894 metadata.

## 500 macro and header comparisons

| Build | Modes | Rows | Outcome |
| --- | --- | ---: | --- |
| [5752ce0ab](base.tsv) | C17 and GNU17 | 100 | Buster lacks the reserved macro |
| [7ee5d1918](candidate.tsv) | C17 and GNU17 | 100 | Buster matches Clang and the public macro stays absent |
| [0bbee4378](selector.tsv) | C23 and GNU23 | 100 | Reading the public macro fails on an undeclared compiler macro |
| [Local combination](joined.tsv) | All four modes | 200 | All three Buster configurations match Clang |

The reference GCC 16.2.0 does not define the reserved macro. It supplies
the public value 1 through its C23 header. Clang 23.1.4 supplies the
reserved value in both editions and the public value in C23. The results
cover hosted and freestanding compilation. They also check command-line
undefinition, replacement with 7 and another undefinition. The columns
are object data between sentinel bytes. A value of 255 marks absence,
while a dash marks no object. The data are never executed.

## C23 integration

[Integration hashes](joined-hashes.txt) · [C23 source](cstdver.c)
· [160 results](cstdver.tsv) · [Original header investigation](https://github.com/buster14a/buster-performance/tree/114a44fd59/docs/measurements/c-matrix-6739-2026-12-29/edition-width).

The local merge tree is `7b2616ff9ec58b39ba70ac61b90433c0303c70d5`.
The two regular drivers and strict opt pass 14/16 in each mode,
including case 2. Cases 13 and 14 need `typeof(nullptr)` in the
complete stddef.h header (#6765 and #6772). Both references pass all
16. This is a separate integration test. The changes do not implement
C23 by themselves.

## Table regeneration

The [checks](regeneration.log) compare the original ids and all prior
offsets, lengths and string bytes, including the zero slot. The original
377 ids are preserved. Two independent dumps are identical and match
the checked-in header. DeepSeek Flash job `261229-080334-94f8`
prepared the initial macro edit. The coordinator regenerated and checked
the table. From the 7ee5d1918 root with OUT set to a new directory, run

```bash
git show 5752ce0ab:src/buster/compiler/predefs.h > "$OUT/original.h"
set -euo pipefail
export LC_ALL=C
mapfile -d '' -t arch < <(BUSTER_HOST_ARCH=vector ./build.sh print-host-flags)
read -ra cf <<<"$(awk '$1=="buster-wf" && $2=="compile"{ $1=$2=""; print }' src/buster/app/drivers.flags)"
read -ra lf <<<"$(awk '$1=="buster-wf" && $2=="link"{ $1=$2=""; print }' src/buster/app/drivers.flags)"
clang "${arch[@]}" "${cf[@]}" -Isrc -DBUSTER_WF_NO_BAKED_PREDEFS -c src/tests/compiler/driver.c -o "$OUT/bootstrap.o"
clang "${arch[@]}" "$OUT/bootstrap.o" "${lf[@]}" -o "$OUT/bootstrap"
"$OUT/bootstrap" --dump-baked-predefs "$OUT/predefs.h"
"$OUT/bootstrap" --dump-baked-predefs "$OUT/predefs-again.h"
cmp "$OUT/predefs.h" "$OUT/predefs-again.h"
sha256sum "$OUT/predefs.h"
cmp "$OUT/predefs.h" src/buster/compiler/predefs.h
set -euo pipefail
export LC_ALL=C
old="$OUT/original.h"
new="$OUT/predefs.h"
cmp <(grep -E '^#define BUSTER_WF_BAKED_.*_ID ' "$old") <(grep -E '^#define BUSTER_WF_BAKED_.*_ID ' "$new")
for key in str_pool ident_str_len ident_str_off;do
    for g in original predefs;do
        awk -v sym="wf_baked_$key[" 'index($0,sym) && /^static const/{p=1;next} /^};/{p=0} p {for(i=1;i<=NF;i++){sub(/,$/,"",$i);if($i!="")print $i}}' "$OUT/$g.h" > "$OUT/$g-$key"
    done
    n=$(wc -l < "$OUT/original-$key")
    if [[ $key == str_pool ]];then test "$n" = 5875;else test "$n" = 378;fi
    head -n "$n" "$OUT/predefs-$key" | cmp - "$OUT/original-$key"
    echo "$key original $n new $(wc -l < "$OUT/predefs-$key") first $n identical"
done
sha256sum "$new"
```

## Reproduction

Use the [pinned environments](../../README.md), [baseline hashes](before-hashes.txt)
and [selector evidence](https://github.com/buster14a/buster-performance/tree/d888a9aa8c/docs/measurements/c-compat-6739-2026-12-29/gates/6740/refresh-0bbee4378).
For the uncommitted combination use a fresh OUT, then `cd "$OUT/srcroot"`
for the two driver builds.

```bash
tree=$(git merge-tree --write-tree 7ee5d1918 0bbee4378)
mkdir -p "$OUT/srcroot"
git archive "$tree" | tar -xf - -C "$OUT/srcroot"
cd "$OUT/srcroot"
mapfile -d '' -t arch < <(BUSTER_HOST_ARCH=vector ./build.sh print-host-flags)
for app in cc opt; do
    read -ra cf <<<"$(awk -v d="buster-$app" '$1==d && $2=="compile"{ $1=$2=""; print }' src/buster/app/drivers.flags)"
    read -ra lf <<<"$(awk -v d="buster-$app" '$1==d && $2=="link"{ $1=$2=""; print }' src/buster/app/drivers.flags)"
    clang "${arch[@]}" "${cf[@]}" -Isrc -c "src/buster/app/$app.c" -o "$OUT/$app.o"
    clang "${arch[@]}" "$OUT/$app.o" "${lf[@]}" -o "$OUT/buster-$app"
done

```

For each run, set NEW to the matching output directory. Set MODES to
`"c17 gnu17"`, `"c23 gnu23"` or `"c17 gnu17 c23 gnu23"` as in the
table above. Use a fresh directory with widths.c and the pinned ORACLE.

```bash
set -euo pipefail
export LC_ALL=C
printf 'driver\tmode\tenvironment\tconfig\tcompile\thosted\t__BOOL_WIDTH__\tBOOL_WIDTH\tfirst_message\n' > results.tsv
for tag in gcc clang cc opt strict;do
    case "$tag" in
        gcc) tool=("$ORACLE" -O2);;
        clang) tool=(clang -O2);;
        cc) tool=("$NEW/buster-cc");;
        opt) tool=("$NEW/buster-opt" -O2 --opt-list --opt-verify);;
        strict) tool=("$NEW/buster-opt" -O2 --opt-strict --opt-list --opt-verify);;
    esac
    for mode in $MODES; do
        for model in hosted freestanding; do
            for config in raw header undef replace set-unset;do
                opts=("-std=$mode" "-f$model")
                if [[ $mode == c* ]];then opts+=(-pedantic-errors); fi
                case "$config" in
                    header) opts+=(-DREAD_LIMITS);;
                    undef) opts+=(-U__BOOL_WIDTH__);;
                    replace) opts+=(-U__BOOL_WIDTH__ -D__BOOL_WIDTH__=7);;
                    set-unset) opts+=(-U__BOOL_WIDTH__ -D__BOOL_WIDTH__=9 -U__BOOL_WIDTH__);;
                esac
                o="$tag-$mode-$model-$config.o"
                rc=0
                "${tool[@]}" "${opts[@]}" -c widths.c -o "$o" > msg.log 2>&1 || rc=$?
                v=$'-\t-\t-'
                if [[ $rc == 0 ]];then
                    objcopy -O binary --only-section=.data "$o" widths.bin
                    v=$(od -An -v -tu1 widths.bin | awk '{for(i=1;i<=NF;i++) a[++n]=$i} END{if(n!=5||a[1]!=173||a[5]!=71)exit 1;printf "%u\t%u\t%u",a[2],a[3],a[4]}')
                else
                    test "$rc" = 1 && test ! -f "$o"
                fi
                msg=$(awk '!/^wf_opt_fn:/{gsub(/\t/," ");print substr($0,1,160);exit}' msg.log)
                printf '%s\t%s\t%s\t%s\t%s\t%s\t%s\n' "$tag" "$mode" "$model" "$config" "$rc" "$v" "${msg:--}" >> results.tsv
            done
        done
    done
done
wc -l results.tsv
```

In a separate directory with cstdver.c, use the [integer header
procedure](https://github.com/buster14a/buster-performance/tree/114a44fd59/docs/measurements/c-matrix-6739-2026-12-29/edition-width) at the combined NEW.
