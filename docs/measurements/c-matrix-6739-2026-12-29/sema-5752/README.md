# Every GNU17 semantic cell on 5752ce0ab

[Source](https://github.com/buster14a/buster/tree/5752ce0abef52f8c0fc373474ddd4a66a6db0702)
· [Matrix totals](summary.tsv) · [Failure counts by issue and slice](issues.tsv)
· [cc](cc.log) · [opt](opt.log) · [Self test](self.log)
· [Driver hashes](drivers.txt) · [Input hashes](hashes.txt).

The unmodified project checker reports 23,176 cells for each driver,
with zero new failures and zero changed or unexpectedly fixed cells.
A known failure is still a failure. The following counts explicitly
separate correct rejections from accepted programs.

| GNU17 outcome | buster-cc | buster-opt -O2 |
| --- | ---: | ---: |
| Accepted with the selected answer | 15,508 | 15,513 |
| Correct rejection | 5,980 | 5,914 |
| Wrong value | 4 | 3 |
| Missing rejection | 1,669 | 1,735 |
| False rejection | 12 | 11 |
| Abnormal end | 3 | 0 |
| Broken control | 0 | 0 |
| Total outstanding | **1,688** | **1,749** |

Both drivers accept 15,508 cells with the selected answer and reject
5,889 correctly in common. Their raw answers differ on 121 cells.
[when](cells/when.tsv) rows 17745 and 17783 and
[evaluates](cells/evaluates.tsv) rows 22607 and 22628 account for the
wrong values. Rows 17745, 22607 and 22628 are wrong in both.
[local](cells/local.tsv) includes the three known abnormal results
in the cc column under #5607. These are separate from rejections.
The largest remaining classification is missing rejections under T4,
including a separate #6202 entry for opt.

## Reference policy

Columns six and seven are the **checked-in** answers of Ubuntu Clang
23.1.8 and GCC 13.3.0 at this source revision. They agree on 22,014
cells. Of 1,162 disagreements the project picks Clang on 1,066 and GCC
on 96. This records the actual policy of the gate. The supplemental
GCC 16.2.0 and Clang 23.1.4 runs in other parts of this record are
independent. GNU17 uses the project driver's `-w -std=gnu17`.
These observations establish neither strict ISO behavior nor coverage
of fallback-disabled optimization. An answer can be a compile result,
a layout, a byte sequence or a runtime result. See the table definitions
in [sema_cells.c](https://github.com/buster14a/buster/blob/5752ce0abef52f8c0fc373474ddd4a66a6db0702/src/tests/compiler/sema_cells.c).

| Matrix | Cells | Reference disagreements | cc accepted correctly | opt accepted correctly |
| --- | ---: | ---: | ---: | ---: |
| [decl](cells/decl.tsv) | 2673 | 24 | 2551 | 2551 |
| [type](cells/type.tsv) | 6400 | 18 | 3332 | 3332 |
| [depth](cells/depth.tsv) | 363 | 0 | 253 | 253 |
| [aligned](cells/aligned.tsv) | 243 | 51 | 243 | 243 |
| [vector](cells/vector.tsv) | 144 | 14 | 124 | 124 |
| [arith](cells/arith.tsv) | 1600 | 0 | 1425 | 1425 |
| [expr](cells/expr.tsv) | 1480 | 72 | 1115 | 1115 |
| [varies](cells/varies.tsv) | 37 | 1 | 19 | 19 |
| [redecl](cells/redecl.tsv) | 4704 | 196 | 2325 | 2325 |
| [names](cells/names.tsv) | 45 | 3 | 18 | 18 |
| [visible](cells/visible.tsv) | 24 | 0 | 10 | 10 |
| [when](cells/when.tsv) | 84 | 3 | 41 | 42 |
| [const](cells/const.tsv) | 3675 | 636 | 2695 | 2695 |
| [automatic](cells/automatic.tsv) | 132 | 51 | 69 | 69 |
| [init](cells/init.tsv) | 560 | 24 | 503 | 503 |
| [local](cells/local.tsv) | 35 | 2 | 31 | 35 |
| [run](cells/run.tsv) | 336 | 0 | 122 | 122 |
| [steps](cells/steps.tsv) | 36 | 0 | 36 | 36 |
| [evaluates](cells/evaluates.tsv) | 83 | 2 | 74 | 74 |
| [convert](cells/convert.tsv) | 252 | 36 | 252 | 252 |
| [into](cells/into.tsv) | 270 | 29 | 270 | 270 |

## Reproduction

Use Linux x86-64 and the [pinned local environment](../README.md).
In the archived tree set `SOURCE` to the root and `OUT` to a new
build directory. With that tree as the working directory run

```bash
mapfile -d '' -t arch < <(BUSTER_HOST_ARCH=vector ./build.sh print-host-flags)
for app in cc opt; do
    read -ra cf <<<"$(awk -v d="buster-$app" '$1==d && $2=="compile"{ $1=$2=""; print }' src/buster/app/drivers.flags)"
    read -ra lf <<<"$(awk -v d="buster-$app" '$1==d && $2=="link"{ $1=$2=""; print }' src/buster/app/drivers.flags)"
    clang "${arch[@]}" "${cf[@]}" -Isrc -c "src/buster/app/$app.c" -o "$OUT/$app.o"
    clang "${arch[@]}" "$OUT/$app.o" "${lf[@]}" -o "$OUT/buster-$app"
done

```

Set `BIN` to `OUT`. From a fresh directory with [refs.c](refs.c)
and [show.h](show.h) run the following Bash commands. The first run
uses the unmodified checker. The second builds a separate reporter
with one include after the per-cell verdict count. It emits the
in-memory results after all tested units have finished. The commands
compare the two complete summaries byte for byte and reject a mismatched
known answer or a missing cell. No input, expectation, pick, checker source
or test in the project is edited. To inspect an individual unit use
`./wf_sema --unit MATRIX ROW PLACE` and append OTHER for crossed rows.
Pass each field as its own quoted argument, omitting a placeholder dash.
Indices in the tables are zero-based.

```bash
set -euo pipefail
export LC_ALL=C
suite="$SOURCE/src/tests/compiler"
data="$SOURCE/src/samples/compiler/sema"
flags=(-std=c17 -O2 -Wall -Wextra -Werror)
clang "${flags[@]}" "$suite/sema.c" -o wf_sema
./wf_sema --self-test clang > self.log
sed '/^        by_verdict\[verdicts\[i\]\] += 1u;$/a #include "show.h"' "$suite/sema.c" > report.c
test "$(grep -c '^#include "show.h"' report.c)" = 1
clang "${flags[@]}" -I"$suite" report.c -o report
clang "${flags[@]}" -I"$suite" refs.c -o refs
./refs "$data/expected.tsv" > reference.tsv
wc -l reference.tsv
sha256sum "$data"/{expected,picks,known,known-opt}.tsv "$suite"/{sema,sema_cells}.c | sed -e 's|  .*/|  |' > hashes.txt
for driver in cc opt; do
    known="$data/known.tsv"
    args=( )
    if [[ "$driver" = opt ]]; then
        known+=",$data/known-opt.tsv"
        args=(-- -O2)
    fi
    checks=(--check "$BIN/buster-$driver" "$data/expected.tsv" "$data/picks.tsv" "$known" clang --jobs 2 "${args[@]}")
    ./wf_sema "${checks[@]}" > "$driver.log"
    ./report "${checks[@]}" > "$driver.raw"
    grep -v '^CELL' "$driver.raw" | cmp - "$driver.log"
    awk -F '\t' '$1=="CELL"{if(NF!=13||$2!=n+0)exit 1;print substr($0,6);n++}END{if(n==0)exit 1}' "$driver.raw" > "$driver.tsv"
    tail -1 "$driver.log"
    wc -l "$driver.tsv"
done

set -euo pipefail
export LC_ALL=C
mkdir cells
paste reference.tsv cc.tsv opt.tsv | awk -F '\t' '
function check(ok){if(!ok){print "invalid row",NR > "/dev/stderr";bad=1;exit 1}}
function simple(s){return s=="" ? "-" : s}
function record(driver,offset,   v,verdict,answer,issue,slice,known,key){
    answer=$(offset+7)
    v=$(offset+8)
    verdict=$(offset+9)
    issue=$(offset+10)
    slice=$(offset+11)
    known=$(offset+12)
    check(verdict=="pass" || verdict=="known")
    check((verdict=="pass")==(v=="accepted right" || v=="refused right"))
    if(verdict=="known"){
        check(issue!="" && ":" known==":" answer)
        key=driver FS issue FS slice
        failed[key,v]++
        issues[key]=1
    }
    total[driver,v]++
    by[matrix,driver,v]++
}
function cols(m,d){
    return by[m,d,"accepted right"]+0 FS (by[m,d,"refused right"]+0) FS (by[m,d,"wrong value"]+0) FS (by[m,d,"missing refusal"]+0) FS (by[m,d,"false refusal"]+0) FS (by[m,d,"abnormal end"]+0) FS (by[m,d,"broken"]+0)
}
BEGIN{
    OFS=FS
    print "matrix","cells","same","chose_clang","chose_gcc","cc_pass","cc_rejection","cc_wrong","cc_missing_rejection","cc_false_rejection","cc_abnormal","cc_broken","opt_pass","opt_rejection","opt_wrong","opt_missing_rejection","opt_false_rejection","opt_abnormal","opt_broken" > "summary.tsv"
    print "driver","issue","slice","wrong_value","missing_rejection","false_rejection","abnormal","broken" > "issues.tsv"
}
{
    check(NF==27 && $1==NR-1 && $1==$4)
    for(i=4;i<=9;i++)check(":" $i==":" $(i+12))
    matrix=$5
    check(matrix ~ /^[a-zA-Z0-9_-]+$/)
    file="cells/" matrix ".tsv"
    if(!size[matrix]++){
        seq[++n]=matrix
        print "index","matrix","row","place","other","clang_23.1.8","gcc_13.3.0","choice","expected","cc","cc_outcome","cc_issue","cc_slice","opt","opt_outcome","opt_issue","opt_slice" > file
    }
    if(":" $2==":" $3){check(":" $2==":" $9);pick="same"}
    else if(":" $9==":" $2){pick="clang"}
    else {check(":" $9==":" $3);pick="gcc"}
    chosen[matrix,pick]++
    record("cc",3)
    record("opt",15)
    print $1,$5,$6,$7,$8,$2,$3,pick,$9,$10,$11,simple($13),simple($14),$22,$23,simple($25),simple($26) > file
}
END{
    if(bad || NR==0)exit 1
    for(i=1;i<=n;i++){
        m=seq[i]
        print m,size[m],chosen[m,"same"]+0,chosen[m,"clang"]+0,chosen[m,"gcc"]+0,cols(m,"cc"),cols(m,"opt") > "summary.tsv"
    }
    for(k in issues)print k,failed[k,"wrong value"]+0,failed[k,"missing refusal"]+0,failed[k,"false refusal"]+0,failed[k,"abnormal end"]+0,failed[k,"broken"]+0 > "issues.tsv"
}'
{ head -1 issues.tsv;tail -n +2 issues.tsv|sort; } > ordered.tsv
mv ordered.tsv issues.tsv
wc -lc cells/*.tsv |sort -rnk2|head -4
awk -F '\t' 'NR>1{for(i=2;i<=19;i++)s[i]+=$i} END{for(i=2;i<=17;i++)printf "%s ",s[i];print ""}' summary.tsv
cat issues.tsv
```
