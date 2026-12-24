#!/usr/bin/env python3
# summary.py DIR PREFIX CORPORA REPS: balanced 4-arm summary (ipra/noipra, A/A control, copy spreads).
import sys, re, statistics as st, collections, os
D = sys.argv[1]
pre = sys.argv[2]
names = sys.argv[3].split(",")
reps = int(sys.argv[4])
P = [0, 48, 1040]
print("%-8s" % "corpus" + "".join("%32s" % f"p{p}" for p in P) + "     mean   (ipra/noipra; ctrl, no/ip spread)")
allc = []
for c in names:
    row = []
    out = "%-8s" % c
    for p in P:
        f = f"{D}/{pre}_{p}_{c}.raw"
        if not os.path.exists(f):
            out += "%32s" % "MISSING"
            continue
        d = collections.defaultdict(list)
        for l in open(f):
            m = re.match(r"sample round=(\d+) .*label=(\S+) .*state=self wall_ns=(\d+).*copy=(\d+) prev", l)
            if m and int(m.group(1)) > 0:
                d[(m.group(2), int(m.group(4)))].append(int(m.group(3)))
        arms = ("noipra", "ipra", "ipra-again", "noipra-again")
        med = {}
        ok = True
        for a in arms:
            vals = [st.median(v) / 1e6 for k, v in sorted(d.items()) if k[0] == a and len(v) == reps]
            if len(vals) != 2:
                ok = False
            med[a] = vals
        if not ok:
            out += "%32s" % "INCOMPLETE"
            continue
        no_all = med["noipra"] + med["noipra-again"]
        ip_all = med["ipra"] + med["ipra-again"]
        r = st.mean(ip_all) / st.mean(no_all)
        ctrl = st.mean(med["noipra-again"]) / st.mean(med["noipra"])
        s_no = 100.0 * (max(no_all) / min(no_all) - 1.0)
        s_ip = 100.0 * (max(ip_all) / min(ip_all) - 1.0)
        row.append(r)
        out += "%32s" % f"{r:.4f} (c{ctrl:.4f} {s_no:.2f}%/{s_ip:.2f}%)"
    if row:
        print(out + f"   {st.mean(row):.4f}")
        allc += row
    else:
        print(out)
if allc:
    print(f"mean of {len(allc)} cells: {st.mean(allc):.4f}")
