#!/bin/bash
# lanes.sh: synthcpp_o at several thread counts, and both linkers' own phase times.
cd ~/buster-fast-bench/auld-claude || exit 2; mkdir -p /dev/shm/auld-claude/synthcpp_o res2
python3 - <<'P'
L={l.split("\t")[0]:l.rstrip("\n").split("\t") for l in open("lists/synthcpp_o.h1.list")}
o=open("lists/lanes.list","w")
for n in (1,2,4,6,7,8,12,15):
    b=L["buster_mt"][:]; b[0]="buster_%d"%n; b[4:4]=["--lanes",str(n)]; o.write("\t".join(b)+"\n")
    a=L["auld_mt"][:]; a[0]="auld_%d"%n; a[4:4]=["--threads=%d"%n]; o.write("\t".join(a)+"\n")
o.write("\t".join(L["buster_mt"])+"\n"+"\t".join(L["auld_mt"])+"\n")
P
bin/linkbench lists/lanes.list 2 21 5 70 warm 77 > res2/lanes.tsv 2> res2/lanes.err
c=$(grep -P '^buster_mt\t' lists/synthcpp_o.h1.list | cut -f4- | tr '\t' ' '); for i in 1 2 3 4 5 6; do ${c/buster-a/buster-a --time} >> res2/buster-time.txt 2>&1; done
c=$(grep -P '^auld_mt\t' lists/synthcpp_o.h1.list | cut -f4- | tr '\t' ' '); for i in 1 2 3 4; do ${c/bin\/auld/bin\/auld --time-trace=res2/auld.$i.json --time-trace-granularity=50} > /dev/null 2>> res2/auld.err; done
rm -rf /dev/shm/auld-claude
