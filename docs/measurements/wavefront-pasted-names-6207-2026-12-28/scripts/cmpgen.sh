#!/bin/bash
# cmpgen.sh CXX GEN SEED UNITS : families that CXX gets wrong and GEN, the same driver without plans, doesn't
t=$(mktemp -d); FZ_OUT=$t/a.txt timeout 280 python3 fuzz.py $1 $3 $4 > $t/a & FZ_OUT=$t/b.txt timeout 280 python3 fuzz.py $2 $3 $4 > $t/b & wait
echo "seed $3 ${FZ_MODE:-all} ${FZ_STR:+with #}: $(cut -d, -f1,2 $t/a), without plans $(cut -d, -f2 $t/b)"
comm -23 <(grep "^==" $t/a.txt | sort) <(grep "^==" $t/b.txt | sort) > $t/only
python3 - $t/a.txt $t/only $1 $3 <<'PY'
import sys,re
only=set(l.strip() for l in open(sys.argv[2])); out=[]; split=0
for b in open(sys.argv[1]).read().split("\n== "):
    b="== "+b.lstrip("= "); h=b.split("\n")[0].strip()
    if h in only:
        def bal(x):
            d=0
            for c in x:
                d+=(c=="(")-(c==")")
                if d<0: return False
            return d==0
        if any(l.startswith("#define") and not bal(l.split(" ",2)[2]) for l in b.split("\n") if l.startswith("#define") and l.count(" ")>1): split+=1
        else: out.append(b)
print(f"  only with plans: {len(only)}, {split} of them with a macro whose parentheses don't match (#6634)")
if out: open(f"t/only_{sys.argv[4]}.txt","w").write("\n".join(out)); print("  others:", [o.split(chr(10))[0] for o in out])
PY
rm -rf $t
