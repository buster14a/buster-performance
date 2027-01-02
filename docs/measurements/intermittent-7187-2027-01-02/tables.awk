# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Human-readable view of the primary results.
function cell(p,lo,hi) {
    return sprintf("%.2f [%.2f, %.2f]",100*p,100*lo,100*hi)
}
function heading(title) {
    print ""
    print "### " title
    print ""
    print "| Outcome | Median | Mean | Scan |"
    print "|---|---:|---:|---:|"
}
function row(i,t,    line,m,key) {
    line="| " t " |"
    for(m=1;m<=3;m++) {
        key=i SUBSEP methods[m]
        if (!(key in values)) exit 2
        line=line " " values[key] " |"
    }
    print line
}
BEGIN {
    split("median mean scan",methods)
    split("t4p t4s t5p t5s t6p case any_pair",who)
    split("0 3168 3696 1584 3696",pad)
    split("clustered scattered",shape)
    print "# False alarms and misses by control"
    print ""
    print "Each cell gives a percentage and pointwise 95% interval across **198 valid screens**."
    print "A named row counts only that control. A case false alarm means at least one control flagged."
    print "A **case miss** means none flagged. **Any pair missed** means one or more failed to flag."
    print "The last two rows bound the five named rates because they use the same placements."
    print ""
    print "See the [study](../README.md) for definitions, [false alarms](false.tsv) for counts,"
    print "[misses](miss.tsv) for exact numerators and [baseline passes](given-pass.tsv) for conditional risks."
    print "Wilson intervals cover binary outcomes and Chernoff intervals cover within-screen averages."
    print "Rounding can display 0 or 100 for rates near an endpoint."
}
$1!="valid" { next }
FILENAME~/false.tsv$/ && $4!="scan_gain" {
    values[$2,$3,0,$5,$4]=cell($9,$10,$11)
}
FILENAME~/miss.tsv$/ && $6!="scan_gain" {
    values[$2,$3,$4,$5,$7,$6]=cell($11,$12,$13)
}
END {
    print ""
    print "## Across five unmodified cases"
    heading("False alarms on at least one case")
    for(j=1;j<=5;j++) row("all" SUBSEP "all" SUBSEP 0 SUBSEP who[j],who[j])
    row("all" SUBSEP "all" SUBSEP 0 SUBSEP "screen","**Whole screen**")
    for(i=1;i<=5;i++) {
        print ""
        print "## " (i<4?"00162.c at -O0":"00129.c at --wf-opt -O2") ", pad " pad[i]
        key=(i<4?0:2) SUBSEP pad[i] SUBSEP
        heading("False alarms")
        for(j=1;j<=6;j++) row(key 0 SUBSEP who[j],j==6?"**Case**":who[j])
        for(k=7;k<=28;k+=7) {
            for(h=1;h<=(k==28?1:2);h++) {
                heading("Misses with +1 on " k (k==28?" launches, both patterns":" " shape[h] " launches"))
                for(j=1;j<=7;j++) {
                    label=j==6?"**Case miss**":(j==7?"Any pair missed":who[j])
                    row(key k SUBSEP shape[h] SUBSEP who[j],label)
                }
            }
        }
    }
}
