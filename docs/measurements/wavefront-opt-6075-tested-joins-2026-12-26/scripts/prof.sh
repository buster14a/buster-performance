# prof.sh TAG "ARMS": user cycles and instructions of sqlite3.c by function, over the four placements
T=/tmp/claude-0/s/038137940478/scratchpad/c75; tag=$1; A=$2; ev=${3:-cycles:u,instructions:u}
tailscale ssh david@benchpress "cd ~/buster-fast-bench/claude-6075-work && rm -f $tag.*; cat > $tag.sh <<'E'
cd ~/buster-fast-bench/claude-6075-work; I=\$(realpath ../claude-6075-s2-sweep-24bef9a196ba8565/wavefront-inputs); Q=\$I/corpus/sqlite; W=/dev/shm/6075p; rm -rf \$W; mkdir -p \$W
for a in $A; do for p in 0 528 1584 2640; do cp pads/\$a-\$p \$W/; done; done
for r in 1 2; do for p in 0 528 1584 2640; do for a in $A; do perf record -q -F 25000 -e $ev -o \$W/\$a-\$p-\$r.data -- bash -c 'for i in 1 2 3 4 5 6 7 8 9 10; do taskset -c 2 '\$W/\$a-\$p' -w -O2 -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -I'\$Q' '\$Q'/sqlite3.c -o '\$W'/o.o; done' 2>/dev/null; done; done; done
for a in $A; do for p in 0 528 1584 2640; do for r in 1 2; do perf script -i \$W/\$a-\$p-\$r.data -F period,event,ip,sym --comm \$a-\$p 2>/dev/null | awk -v a=\$a '{for(i=1;i<=NF;i++) if(\$i~/:u:?\$/){k=\$i" "\$(i+2); c[k]+=\$(i-1); break}} END{for(k in c) print a, k, c[k]}'; done; done; done > $tag.txt; rm -rf \$W
E
EXCLUSIVE_OWNER=claude-6075-work EXCLUSIVE_TITLE='Conditions that jump at once' EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/6075 ~/buster-fast-bench/exclusive.sh timeout -k 5 118 bash $tag.sh; echo exit \$?; wc -l $tag.txt" ; tailscale ssh david@benchpress "cat ~/buster-fast-bench/claude-6075-work/$tag.txt" > $T/ct/$tag.txt
cat > $T/prof.py <<'P'
import sys,collections,re
D=collections.defaultdict(float); A=[]
for l in open(sys.argv[1]):
    p=l.split()
    if len(p)==4:
        s=re.sub(r'\.(\d+|cold|constprop\.\d+|isra\.\d+)+$','',p[2]); D[(p[0],p[1].strip(':'),s)]+=float(p[3])/80; A+=[p[0]] if p[0] not in A else []
E=sorted({k[1] for k in D}); S={k[2] for k in D}; B=sys.argv[2]; O=[a for a in A if a!=B]
for e in E: print(e,*('%s %.2f M'%(a,sum(v for k,v in D.items() if k[0]==a and k[1]==e)/1e6) for a in A))
for e in E:
    print('--',e,'base',B,'others',O)
    for s in sorted(S,key=lambda s:-max(abs(D[(a,e,s)]-D[(B,e,s)]) for a in O))[:int(sys.argv[3])]: print('  %-46s %8.0f k'%(s,D[(B,e,s)]/1e3),*('%+7.0f k'%((D[(a,e,s)]-D[(B,e,s)])/1e3) for a in O))
P
python3 $T/prof.py $T/ct/$tag.txt P 24
