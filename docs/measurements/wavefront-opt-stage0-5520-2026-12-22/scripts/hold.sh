#!/bin/bash
# hold.sh KIND [PLACEMENT] [ROUNDS]: the runs of one hold of the 9700X's lock (call it through exclusive.sh). CPU 2, outputs in out/.
export LC_ALL=C; cd "$(dirname "$0")" || exit 1; k=$1; p=${2:-0}; n=${3:-25}; W=/dev/shm/5520s0; mkdir -p $W out; o=out/$k.$p.txt
C=$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang
arms=(o0 opt be bei bec cl2 cl3); A=${#arms[@]}; EV=cycles:u,instructions:u,branch-misses:u,cycles:k
SF="-w -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -c sqlite3.c"
{ echo "# $k $p $n $(date -u +%FT%TZ) load $(cut -d' ' -f1-3 /proc/loadavg)"; ps -eo psr,pcpu,etimes,comm --sort=-pcpu | sed -n 2,4p | sed 's/^/# /'; } >> $o
one() { # LABEL COMMAND...: label, exit status, cycles:u, instructions:u, branch-misses:u, cycles:k, hash of the output that has no times
  local l=$1; shift; perf stat -x, -e $EV -o $W/st taskset -c 2 "$@" > $W/out 2>&1; local s=$?
  echo "$l $s $(grep -E 'cycles|instr|branch' $W/st | cut -d, -f1 | tr '\n' ' ')$(grep -v 'TOTAL\|\.[0-9][0-9][0-9]s$' $W/out | md5sum | cut -c1-8)" >> $o
}
case $k in
st|lua|rad) for a in "${arms[@]}"; do cp $a.$k.$p $W/$a; chmod +x $W/$a; done; [ $k = rad ] && cp raddbg_c0g $W/input
  for ((r=0;r<n;r++)); do for ((i=0;i<A;i++)); do a=${arms[$(( ((r%2 ? A-1-i : i) + r) % A ))]}
    case $k in st) one "st $p $a $r" $W/$a --size 25 --verify --testset main;;
      lua) for s in arithmetic calls closures strings tables; do one "$s $p $a $r" $W/$a $s.lua; done;;
      rad) rm -f $W/$a.rdi; one "rad $p $a $r" $W/$a --rdi $W/input --out:$W/$a.rdi --thread_count:1;; esac
  done; done; [ $k = rad ] && (cd $W; sha256sum *.rdi | cut -c1-16,65- | sed 's/^/# rdi /') >> $o;;
wallx|wallz) m=x86-64; [ $k = wallz ] && m=znver5
  ./wf_bench --cpu 2 --reps $n --bytes 9507037 --raw out/$k.raw --pair -- ours ./wf-opt -O2 --opt-strict -march=$m $SF -o $W/a.o ::: clang-O2 $C -O2 -march=$m $SF -o $W/b.o ::: clang-O3 $C -O3 -march=$m $SF -o $W/c.o >> $o 2>&1; echo "# exit $?" >> $o;;
wallo) ./wf_bench --cpu 2 --reps $n --bytes 9507037 --copies 4 --copy-dir $W --raw out/$k.raw --pair -- cc-O0 ./wf-cc $SF -o $W/a.o ::: opt-x64 ./wf-opt -O2 --opt-strict $SF -o $W/b.o ::: opt-z5 ./wf-opt -O2 --opt-strict -march=znver5 $SF -o $W/c.o >> $o 2>&1; echo "# exit $?" >> $o
  for r in $(seq 15); do one "cost opt $r" ./wf-opt -O2 --opt-strict $SF -o $W/a.o; one "cost cc $r" ./wf-cc $SF -o $W/a.o; done;;
samples) cp wf-opt $W/wf-opt; chmod +x $W/wf-opt
  while read -r name ev c runs; do rm -f $W/ips; for r in $(seq $runs); do perf record -q -e $ev -c $c -o $W/p.data taskset -c 2 $W/wf-opt -O2 --opt-strict $SF -o $W/a.o 2>> $W/err || echo "# FAIL $name $r" >> $o
      perf script -i $W/p.data -F comm,ip 2>> $W/err | awk '$1=="wf-opt"{print $2}' >> $W/ips; done
    echo "# event $name $ev period $c runs $runs samples $(wc -l < $W/ips)" >> $o; sort $W/ips | uniq -c | awk -v n=$name '{print n,$2,$1}' >> $o; done < events.$p;;
al|t2) T=(o0 opt cl2 cl3 o0z optz cl2z cl3z); for q in 0 1 2; do for r in 1 2 3; do for ((i=0;i<8;i++)); do a=${T[$(((i+r+q)%8))]}
      taskset -c 2 ./$a.$k.$q bench all 0 | sed "s/^/$a $q $r /" >> $o; [ ${PIPESTATUS[0]} = 0 ] || echo "# FAIL $a $q $r" >> $o; done; done; done
  if [ $k = t2 ]; then for q in 0 1 2; do for r in 1 2 3; do for h in t1_matmul_f32_480:20 t1_matmul_f64_480:10 t1_matvec_f32_480:2000 t1_fir_f32_taps64:4000 t2_compact_u8_50:40000 t2_compact_u32_50:10000 t2_compact_u64_50:2000 t3_find_u8_1023:5000000 t3_find_u8_4095:1500000 t4_lut16_4096:1500000 t4_lut64_4096:1500000 t4_lut256_4096:1000000 t5_crc_const_4096:400000 t5_crc_runtime_4096:400000; do
      taskset -c 2 ./cl3z.t2.$q bench-hand ${h%:*} ${h#*:} | sed "s/^/hand $q $r /" >> $o; done; done; done; fi;;
esac
echo "# end $(date -u +%FT%TZ) load $(cut -d' ' -f1-3 /proc/loadavg)" >> $o; rm -rf $W
