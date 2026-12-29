# Pedantic diagnostics after review

[Revision 593a5d611](https://github.com/buster14a/buster/commit/593a5d611d84d0c2f2f3df11f43eb6bf61a5a925)
· [16 gates](wf_gates.log) · [binary hashes](binary-sha256.txt)
· [earlier head](../README.md) · [review](https://github.com/buster14a/buster/pull/6831)

The first client of the severity policy remains sizeof of a void type or
expression. The tests below use Linux x86-64, GCC 16.2.0, Clang 23.1.4
and the two Wavefront drivers. The full local run used
`wf_gates --require-qemu --arch vector --inputs "$INPUTS"`.
The separate [unchanged module check](593a5d611-original.log) reports
the four inherited problems in #6818 and #6855.
[Comparison with both ownership edits](593a5d611-both.log) gives zero.
Repeat the unchanged check on the integrated revision before qualification.

## Outcomes

* The [original 480 observations](results.tsv) preserve the first eight
  columns of [the original table](../results.tsv) exactly. All 288 Buster
  exit decisions match GCC. The earlier Clang difference on the source
  of a system header macro remains. The paired expression in case 9 gets
  two warnings and one hard error in the corresponding modes.
* [300 before](baseline/mix.tsv) · [300 after](review/mix.tsv).
  The full set of 15 individual and batch inputs agrees on warning counts
  with both references in both dialects under `-pedantic`.
  Switching from user to system headers in one batch used to produce
  eight warnings, the reverse and alternating orders zero. All three now
  produce four. Two live user inclusions of the same unguarded header
  produce two warnings. The two mixed orders each produce one. Two
  system inclusions produce none. The offset, constant-expression and
  unselected generic controls each produce one. The explicit extension
  control stays silent.
* [220 further observations](extended/mix.tsv) check identical or conflicting
  macro redefinition, nested include_next, interleaved inclusions and
  locations in the main file and headers. The user macro redefinition
  under ISO C17 with `-pedantic` is a hard error under #6795. GCC and
  Clang warn and continue. Both references also warn on include_next
  in a user header. Buster skips this separate extension diagnostic.
  Both direct user occurrences remain visible and system ones suppressed.
  These differences still require diagnostic policy work.
* [144 size controls](growth/growth.tsv) · [54 around the diagnostic limit](growth/boundary.tsv).
  Independent file-scope assertions give one warning per line through
  4,096 lines, in order, and leave fresh outputs. Default mode stays
  silent. With pedantic errors, recovery across independent declarations
  emits at most 20 hard errors per unit, per BUSTER_WF_DIAG_LIMIT.
  I initially expected only one error for the whole unit. Separate
  declarations recover independently, confirmed at 19, 20 and 21.
  All tested hard errors remove the current unit's stale outputs.
  The in-tree driver tests also exercise forced allocation failure and
  artificial capacity limits. These tables do not measure throughput.

## Source and ordering

The diagnostic buffer now remembers the header occurrence, including
the classification used when a declaration is first read. Repeated
active user occurrences receive distinct spans. Sorting is deterministic
within each file. The primary file comes first, then headers by span,
with ascending byte offsets. This does not promise encounter order across
files. The rollback mark includes overflow accounting. Initial allocation
failure and exhausted capacity fail the compilation with a diagnostic.
Recheck the same invariants when the preamble implementation changes.

In the batch results, F means a fresh object or dependency file, a dash
means absent, S means a seeded stale output, E means empty and X means
invalid. A failed batch can stop at its first failing unit, leaving later
unprocessed units' seeded files untouched. Do not treat them as new output.

## Reproduce

Use the [original loop](../README.md) with the new gate binaries for the
first table. Set `NEW` to the corresponding binary directory and
`ORACLE` to pinned GCC. Use the same input files from review for both
the old and the new driver pair. Run this in the fresh review directory.

```bash
set -euo pipefail
export LC_ALL=C
printf 'case\tdriver\tmode\tseverity\tstatus\twarnings\terrors\tobjects\tdependencies\tmessages\n' > mix.tsv
for k in first_user first_sys both neither user1 user2 sys1 sys2 offset constant generic ext us su alter; do
    case "$k" in
        us) units=(user1 user2 sys1 sys2) ;;
        su) units=(sys1 sys2 user1 user2) ;;
        alter) units=(sys1 user1 sys2 user2) ;;
        *) units=("$k") ;;
    esac
    for tag in gcc clang cc opt strict; do
        case "$tag" in
            gcc) args=("$ORACLE" -O2) ;;
            clang) args=(clang -O2) ;;
            cc) args=("$NEW/buster-cc") ;;
            opt) args=("$NEW/buster-opt" -O2 --opt-list --opt-verify) ;;
            strict) args=("$NEW/buster-opt" -O2 --opt-strict --opt-list --opt-verify) ;;
        esac
        for mode in c17 gnu17; do
            for severity in pedantic pedantic-errors; do
                key=$k.$tag.$mode.$severity
                for unit in "${units[@]}"; do
                    printf 'stale\n' > "$unit.o"
                    printf 'stale\n' > "$unit.d"
                done
                rc=0
                "${args[@]}" "-std=$mode" "-$severity" -isystem common -MD -c "${units[@]/%/.c}" > "$key.log" 2>&1 || rc=$?
                warns=$(grep -c 'warning:' "$key.log" || :)
                errs=$(grep -c 'error:' "$key.log" || :)
                objects= deps=
                for unit in "${units[@]}"; do
                    for ext in o d; do
                        file="$unit.$ext"
                        if ! test -f "$file"; then value=-
                        elif cmp -s "$file" <(printf 'stale\n');then value=S
                        elif ! test -s "$file";then value=E
                        elif test "$ext" = o && readelf -h "$file" >/dev/null 2>&1;then value=F
                        elif test "$ext" = d && grep -q "$unit.c" "$file";then value=F
                        else value=X; fi
                        if test "$ext" = o;then objects+=$value;else deps+=$value;fi
                    done
                done
                msg=$(awk '/warning:|error:/{print}' "$key.log" |tr '\t' ' ' |paste -sd '|' -)
                printf '%s\t%s\t%s\t%s\t%d\t%d\t%d\t%s\t%s\t%s\n' "$k" "$tag" "$mode" "$severity" "$rc" "$warns" "$errs" "$objects" "$deps" "${msg:--}" >> mix.tsv
            done
        done
    done
done
wc -l mix.tsv
awk -F '\t' '$3=="c17" && $4=="pedantic" {if($2=="gcc")printf "%-12s",$1;printf " %d/%d",$5,$6;if($2=="strict")print ""}' mix.tsv
```

Use the files in extended for the second batch.

```bash
set -euo pipefail
export LC_ALL=C
printf 'case\tdriver\tmode\tseverity\tstatus\twarnings\terrors\tobjects\tdependencies\tmessages\n' > mix.tsv
for k in redef_user redef_sys same_user same_sys after prior interleaved mixed us su alter; do
    case "$k" in
        us) units=(same_user same_sys mixed interleaved) ;;
        su) units=(same_sys same_user interleaved mixed) ;;
        alter) units=(prior after mixed interleaved) ;;
        *) units=("$k") ;;
    esac
    for tag in gcc clang cc opt strict; do
        case "$tag" in
            gcc) args=("$ORACLE" -O2) ;;
            clang) args=(clang -O2) ;;
            cc) args=("$NEW/buster-cc") ;;
            opt) args=("$NEW/buster-opt" -O2 --opt-list --opt-verify) ;;
            strict) args=("$NEW/buster-opt" -O2 --opt-strict --opt-list --opt-verify) ;;
        esac
        for mode in c17 gnu17; do
            for severity in pedantic pedantic-errors; do
                key=$k.$tag.$mode.$severity
                for unit in "${units[@]}"; do
                    printf 'stale\n' > "$unit.o"
                    printf 'stale\n' > "$unit.d"
                done
                rc=0
                "${args[@]}" "-std=$mode" "-$severity" -I before -isystem common -MD -c "${units[@]/%/.c}" > "$key.log" 2>&1 || rc=$?
                warns=$(grep -c 'warning:' "$key.log" || :)
                errs=$(grep -c 'error:' "$key.log" || :)
                objects= deps=
                for unit in "${units[@]}"; do
                    for ext in o d; do
                        file="$unit.$ext"
                        if ! test -f "$file"; then value=-
                        elif cmp -s "$file" <(printf 'stale\n');then value=S
                        elif ! test -s "$file";then value=E
                        elif test "$ext" = o && readelf -h "$file" >/dev/null 2>&1;then value=F
                        elif test "$ext" = d && grep -q "$unit.c" "$file";then value=F
                        else value=X; fi
                        if test "$ext" = o;then objects+=$value;else deps+=$value;fi
                    done
                done
                msg=$(awk '/warning:|error:/{print}' "$key.log" |tr '\t' ' ' |paste -sd '|' -)
                printf '%s\t%s\t%s\t%s\t%d\t%d\t%d\t%s\t%s\t%s\n' "$k" "$tag" "$mode" "$severity" "$rc" "$warns" "$errs" "$objects" "$deps" "${msg:--}" >> mix.tsv
            done
        done
    done
done
wc -l mix.tsv
awk -F '\t' '$3=="c17" && $4=="pedantic" {if($2=="gcc")printf "%-12s",$1;printf " %d/%d",$5,$6;if($2=="strict")print ""}' mix.tsv
```

Run the following separately in fresh directories. For the boundary set
replace the count list with `19 20 21` and name the resulting table
boundary.tsv. The assertion count does not affect the required gates.

```bash
set -euo pipefail
export LC_ALL=C
printf 'count\tdriver\tmode\tseverity\texit\twarnings\terrors\tobject\tdependencies\tfirst\tlast\n' > growth.tsv
for count in 0 1 63 64 65 192 1024 4096;do
    awk -v n=$count 'BEGIN{for(i=0;i<n;++i)print "_Static_assert(sizeof(void) == 1, \"extension\");";print "int f(void) { return 0; }"}' > notes.c
    for drv in cc opt strict;do
        case $drv in
            cc) args=("$NEW/buster-cc");;
            opt) args=("$NEW/buster-opt" -O2 --opt-list --opt-verify);;
            strict) args=("$NEW/buster-opt" -O2 --opt-strict --opt-list --opt-verify);;
        esac
        for mode in c17 gnu17;do
            for sev in default pedantic pedantic-errors;do
                args2=("-std=$mode")
                if [[ $sev != default ]];then args2+=("-$sev");fi
                key=$count.$drv.$mode.$sev
                printf 'stale\n' > notes.o
                printf 'stale\n' > notes.d
                rc=0
                "${args[@]}" "${args2[@]}" -c -MD notes.c > "$key.log" 2>&1 || rc=$?
                warns=$(grep -c 'warning:' "$key.log" || :)
                errs=$(grep -c 'error:' "$key.log" || :)
                obj=-
                if test -f notes.o;then obj=X; if readelf -h notes.o >/dev/null 2>&1;then obj=F;fi;fi
                dep=-
                if test -f notes.d;then dep=X; if grep -q 'notes.c' notes.d;then dep=F;fi;fi
                read -r first last < <(awk -F: '/warning:/{if(!n++)first=$2;last=$2} END{print first+0,last+0}' "$key.log")
                printf '%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s\n' "$count" "$drv" "$mode" "$sev" "$rc" "$warns" "$errs" "$obj" "$dep" "$first" "$last" >>growth.tsv
            done
        done
    done
done
awk -F '\t' 'NR>1{err=($4=="pedantic-errors"&&$1>0); want=$4=="pedantic"?$1:0;expected=err?($1<20?$1:20):0; if(($5!=0)!=err||$6!=want||$7!=expected||$8!=(err?"-":"F")||$9!=$8||$10!=(want?1:0)||$11!=want){print;bad++}}END{print NR-1, bad+0,"differences";exit bad>0}' growth.tsv
```
