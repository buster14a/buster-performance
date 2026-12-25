#!/bin/bash
D=$1; H=$(cd $(dirname $0) && pwd); W=/dev/shm/claude-6319-cy; rm -rf $W; mkdir -p $W/obase $W/onew; SQ=$(find $D/wavefront-inputs/ -name sqlite3.c | head -1)
sed "s#INP#$D/wavefront-inputs#g" $H/lua.args > $W/lua; printf '%s\n' -I$(dirname $SQ) -c $SQ -o s.o > $W/sqlite
for k in 1 2 3 4 5 6 7 8 9 10; do cp $H/bin/base.0 $W/base$k; cp $H/bin/new.0 $W/new$k; done
cat > $W/run.sh <<'E2'
#!/bin/bash
mapfile -t A < $1; for i in $(seq 1 $3); do $2 -w "${A[@]}" > /dev/null 2>&1; done
E2
chmod +x $W/run.sh $W/base* $W/new*
for r in 1 2 3; do for k in 1 2 3 4 5 6 7 8 9 10; do for c in lua:48 sqlite:40; do for a in base new; do (cd $W/o$a; taskset -c 2 perf record -q -e cycles -c 100003 -o $W/p.${c%:*}.$a.$r.$k $W/run.sh $W/${c%:*} $W/$a$k ${c#*:} > /dev/null 2>&1); done; done; done; done
for c in lua sqlite; do for a in base new; do for f in $W/p.$c.$a.*; do perf script -i $f -F comm,ip 2>/dev/null | awk -v a=$a 'index($1,a)==1{print $2}'; done | sort | uniq -c > $H/cy.$c.$a; done; done
rm -rf $W
