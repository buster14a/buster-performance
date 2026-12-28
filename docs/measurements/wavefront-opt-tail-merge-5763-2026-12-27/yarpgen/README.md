# Cross-checking the diagnostic change

The [commands](../steps.md#yarpgen-in-six-disjoint-ranges) use the upstream generator and the unmodified list of [expected refusals](https://github.com/buster14a/buster/blob/6343cab5513084c774b2fcf11b27b265fc95d11a/src/samples/compiler/opt/exec/yarpgen_known.tsv). The original harness [mismatched all 104](../checks/yarpgen-before.log) on the short-return experiment because their diagnostics acquired source locations. The two-worker and single-worker runs with the fixed reader had no new failures but timed out on some of the large Clang references, making a single run incomplete. See [the two-worker](../checks/yarpgen-two.log) and [serial](../checks/yarpgen-serial.log) logs.

**At handoff, the [trial range 80–119](y-trial-80-119.log) is complete.** The 9700X produced Clang answers for 30 of 40 seeds. At each level 27 were correct and three were expected refusals. All 12 expectations matched, including those for 86 and 108. The serial full run on the build host also timed out at 926. A previous run timed out at 1391.

For complete disjoint coverage, the trial still needs 1–79, 120–915 and 936–1380 on the build host, plus 916–935 and 1381–1400 on the 9700X. All six ranges remain on the fixes-only build. Keep the time limits and all expected reasons unchanged. [The recipe](../steps.md#yarpgen-in-six-disjoint-ranges) gives the build and run commands for both sets of binaries.

The following optional check is for **after** collecting the missing logs. Save each run as `y-{trial,fixes}-FIRST-LAST.log` here in a working copy. The columns count correct answers and refusals per optimization level and expected failures over all four levels. The check compares the set of 277 missing Clang references with the original run. Use Bash with `set -euo pipefail` and set `R` to the record's absolute path.

```bash
(
cd "$R/yarpgen"
printf 'build\tfirst\tlast\tsite\tprograms\tno_program\tno_end\tcompared\tright_each\trefused_each\tknown\n'
for name in trial fixes;do
    first=1
    total=0
    for range in 1:79 80:119 120:915 916:935 936:1380 1381:1400;do
        a=${range%:*}
        b=${range#*:}
        test "$a" = "$first"
        first=$((b+1))
        case "$a" in 80|916|1381) site=9700X;; *) site=Cloud;; esac
        f="y-$name-$a-$b.log"
        awk -v name="$name" -v a="$a" -v b="$b" -v site="$site" '
            $2=="programs," {
                if(summary++ || $1!=b-a+1 || $4!="compared") exit 1
                n=$1; used=$3
            }
            $2=="is" && $3=="left" {
                if($1<a||$1>b||$5!="no"||$6!="program"||dropped[$1]++) exit 1
                absent++
            }
            $1 ~ /^O[0-3]:$/ {
                if(level[$1]++ || $4!=0 || $8!=0 || $2+$6!=used) exit 1
                if(levels++ && (right!=$2 || refused!=$6)) exit 1
                right=$2; refused=$6
            }
            $2=="known" {
                if(totals++ || $4!=0 || $6!=0 || $1!=4*refused) exit 1
                known=$1
            }
            END {
                if(summary!=1||levels!=4||totals!=1||used+absent>n) exit 1
                OFS="\t"; print name,a,b,site,n,absent,n-used-absent,used,right,refused,known
            }' "$f"
        known=$(awk '$2=="known"{print $1}' "$f")
        total=$((total+known))
    done
    test "$first" = 1401
    test "$total" = 104
    diff -u <(awk '/is left out: no program/{print $1}' ../checks/yarpgen-before.log |sort -n) \
            <(awk '/is left out: no program/{print $1}' y-"$name"-[0-9]*-[0-9]*.log |sort -n)
done
)
```
