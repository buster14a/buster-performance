#!/bin/bash
# reg.sh TAG BASE HEAD: the checks that are right with BASE and wrong with HEAD, over both generators
here=$(cd "$(dirname "$0")" && pwd); t=$1
( "$here"/run.sh gen.py "$2" "$SG" 500 ${t}b > $t.1 ) & ( "$here"/run.sh gen.py "$3" "$SG" 500 ${t}h > $t.2 ) & ( "$here"/run.sh genf.py "$2" "$SF" ${NF:-105} ${t}b > $t.3 ) & ( "$here"/run.sh genf.py "$3" "$SF" ${NF:-105} ${t}h > $t.4 ) & wait
grep -h "checks\|refuses" $t.[1-4]
for g in gen genf; do for a in b h; do sed 's/  GOT.*//' diff_$t${a}_$g.py.txt | sort > $t$a; done; echo "$g: right on base, wrong on head: $(comm -13 ${t}b ${t}h | tee new_${t}_$g | wc -l)"; done
