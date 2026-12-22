#!/bin/bash
# sb.sh KIND: the runs of one hold of the 9700X's lock for the scoreboard. CPU 2, outputs in ../out/.
export LC_ALL=C; cd "$(dirname "$0")" || exit 1; k=$1; o=../out/sb.$k.txt
{ echo "# $k $(date -u +%FT%TZ) load $(cut -d' ' -f1-3 /proc/loadavg)"; ps -eo psr,pcpu,etimes,comm --sort=-pcpu | sed -n 2,4p | sed 's/^/# /'; } >> $o
case $k in
al) A=(../opt.al.0 ../optz.al.0 clang.fma.al clang.nofma.al clangr.fma.al clangr.nofma.al ispc16.fma.al ispc32.fma.al ispc64.fma.al ispc16.nofma.al ispc32.nofma.al ispc64.nofma.al mlir.al);;
t2) A=(../optz.t2.0 ../cl3z.t2.0 ispc16.t2 ispc32.t2 ispc64.t2 mlir.t2);;
broad) taskset -c 2 ./broad >> $o || echo "# FAIL broad" >> $o; A=();;
esac
n=${#A[@]}; for r in 1 2 3 4 5; do for ((i=0;i<n;i++)); do a=${A[$(((i+r)%n))]}; b=${a##*/}
  taskset -c 2 ./$a bench all 0 | sed "s/^/$b $r /" >> $o; [ ${PIPESTATUS[0]} = 0 ] || echo "# FAIL $a $r" >> $o; done
  if [ $k = t2 ]; then for h in t1_matmul_f32_480:20 t1_matmul_f64_480:10 t1_matvec_f32_480:2000 t1_fir_f32_taps64:4000 t2_compact_u8_50:40000 t2_compact_u32_50:10000 t2_compact_u64_50:2000 t3_find_u8_1023:5000000 t3_find_u8_4095:1500000 t4_lut16_4096:1500000 t4_lut64_4096:1500000 t4_lut256_4096:1000000 t5_crc_const_4096:400000 t5_crc_runtime_4096:400000; do
    taskset -c 2 ../cl3z.t2.0 bench-hand ${h%:*} ${h#*:} | sed "s/^/hand $r /" >> $o; done; fi; done
echo "# end $(date -u +%FT%TZ) load $(cut -d' ' -f1-3 /proc/loadavg)" >> $o
