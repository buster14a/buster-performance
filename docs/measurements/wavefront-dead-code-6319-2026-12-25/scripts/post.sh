#!/bin/bash
H=$(cd $(dirname $0) && pwd); W=/dev/shm/claude-6319-cy
for c in lua sqlite; do for a in base new; do ls $W/p.$c.$a.* | xargs -P 8 -I{} sh -c 'perf script -i {} -F comm,ip 2>/dev/null | awk -v a='$a' "index(\$1,a)==1{print \$2}" | sort | uniq -c > {}.txt'; cat $W/p.$c.$a.*.txt | awk '{n[$2]+=$1} END{for(k in n) print n[k],k}' > $H/cy.$c.$a; echo "$c $a $(ls $W/p.$c.$a.*.txt | wc -l)"; done; done
rm -rf $W
