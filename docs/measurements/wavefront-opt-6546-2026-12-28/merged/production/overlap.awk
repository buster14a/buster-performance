# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Read the arena-offset table, then the differing bytes of the cumulative dumps.
# Either earlier row names overlap the tq_old instructions and auxiliary bytes,
# or the unexplained inline offsets lie beyond the new function's high end.
BEGIN {
    OFS = "\t"
    print "snapshot","arm","slot","name","section","offset","absolute","end","outside"
}
NR == FNR {
    if (FNR == 1) next
    key = $1 FS $2 FS $4
    sym[key] = $5
    last[key] = $7
    start[key,"blocks"] = $8
    start[key,"insts"] = $10
    start[key,"aux"] = $12
    start[key,"succs"] = $16
    next
}
FNR == 1 { next }
{
    name = $1
    if (!sub(/-[0-9]+[.]ir$/, "", name)) exit 1
    if (name == "values-type_quals") {
        if ($5 != "insts" && $5 != "aux") exit 2
        for (i = 1; i <= 2; ++i) {
            key = name FS (i == 1 ? "parent" : "corrected") FS
            if (sym[key $3] != $4 || sym[key 5] != "tq_old" || start[key $3,$5] != start[key 5,$5]) exit 3
        }
        key = $5 FS $6 FS $8 FS $9
        ++seen[key]
        if ($3 == 5 && $2 == 5) ++original[key]
        ++tq
    } else if ($5 != "insts" && $5 != "aux") {
        if (name !~ /^values-always_inline/ || $8 != 0 || $9 != 16) exit 4
        for (i = 1; i <= 2; ++i) {
            a = i == 1 ? "corrected" : "resolved"
            key = name FS a FS
            if (sym[key $3] != $4 || !(key $2 in last)) exit 5
            pos = start[key $3,$5] + $6
            used = last[key $2]
            if (pos <= used) exit 6
            print $1, a, $3, $4, $5, $6, pos, used, pos - used
            if (!addr[$1,a]) addr[$1,a] = pos
            if (addr[$1,a] != pos) exit 7
            ++stale
        }
    }
}
END {
    if (tq != 1100 || stale != 24) exit 8
    for (key in seen) if (seen[key] != 50 || original[key] != 1) exit 9
}
