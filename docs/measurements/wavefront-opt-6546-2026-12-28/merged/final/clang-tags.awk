# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Read the access node of each LLVM load's !tbaa tag, including field-path tags.
# Translate the scalar node to Buster's numeric classes for these cases only.
BEGIN { OFS = "\t" }
/^define / {
    if (!match($0, /@f[0-9][0-9]\(/)) exit 1
    fn = substr($0, RSTART + 1, 3)
    ++fns
}
/ = load / {
    if (fn == "" || !match($0, /!tbaa ![0-9]+/)) exit 2
    tag[++n] = substr($0, RSTART + 6, RLENGTH - 6)
    func[n] = fn
    vol[n] = $0 ~ /load (atomic )?volatile /
    atomic[n] = $0 ~ /load atomic /
    if (atomic[n] && $0 !~ / seq_cst,/) exit 3
}
/^![0-9]+ = !\{![0-9]+, ![0-9]+, / {
    node[$1] = $4
    sub(/,$/, "", node[$1])
}
/^![0-9]+ = !\{!"omnipotent char",/ { id[$1] = 0 }
/^![0-9]+ = !\{!"int",/ { id[$1] = 3 }
/^![0-9]+ = !\{!"p1 int",/ { id[$1] = 13 }
END {
    if (fns != (inferred ? 16 : 87) || n != (inferred ? 17 : 95)) exit 4
    for (i = 1; i <= n; ++i) {
        if (!(tag[i] in node) || !(node[tag[i]] in id)) exit 5
        print func[i], id[node[tag[i]]], vol[i], atomic[i]
    }
}
