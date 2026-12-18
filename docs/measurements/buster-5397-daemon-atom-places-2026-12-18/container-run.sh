# run.sh LD PIEFLAG [extra ldflags]
LD=$1; PIE=$2; shift 2; EXTRA="$*"
S=$PWD/sock.$$
$LD --daemon --socket $S >daemon.log 2>&1 &
DP=$!
for i in $(seq 50); do [ -S $S ] && break; sleep 0.1; done
for n in tls min big; do
  sh gen.sh $n 0; clang -O1 $PIE -c $n.c -o $n.o
  BUSTER_LD_SOCKET=$S clang $PIE --ld-path=$LD $n.o -o $n.d $EXTRA; ./$n.d > out0 2>&1; r0=$?
  sh gen.sh $n 1; clang -O1 $PIE -c $n.c -o $n.o
  BUSTER_LD_SOCKET=$S clang $PIE --ld-path=$LD $n.o -o $n.d $EXTRA; ./$n.d > out1 2>&1; r1=$?
  clang $PIE --ld-path=$LD $n.o -o $n.f $EXTRA; ./$n.f > outf 2>&1; rf=$?
  same=$(cmp -s out1 outf && [ $r1 = $rf ] && echo ok || echo DIFF)
  bytes=$(cmp -l $n.d $n.f 2>/dev/null | wc -l)
  echo "$n $PIE $EXTRA: seed rc=$r0 edit rc=$r1 fresh rc=$rf run=$same differing_bytes=$bytes"
done
$LD --stop --socket $S >/dev/null 2>&1; wait $DP 2>/dev/null; rm -f $S
