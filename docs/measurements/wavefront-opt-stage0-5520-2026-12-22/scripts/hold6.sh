#!/bin/bash
# hold6.sh KIND: the second round, one hold each: what the first round's time limit cut, and the failed store forwarding
export LC_ALL=C; cd "$(dirname "$0")" || exit 1; k=$1; W=/dev/shm/5520k; mkdir -p $W out; o=out/r2.$k.txt; echo "# $k $(date -u +%FT%TZ) load $(cut -d' ' -f1-3 /proc/loadavg)" >> $o
C=$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang; SF="-w -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -c sqlite3.c"
stat() { local l=$1; shift; perf stat -x, -e cycles:u,instructions:u,ls_bad_status2.stli_other:u,ls_stlf:u -o $W/st taskset -c 2 "$@" > /dev/null 2>&1; echo "$l $? $(grep -E 'cycles|instr|stl' $W/st | cut -d, -f1 | tr '\n' ' ')" >> $o; }
case $k in
stlf) for r in 1 2 3; do for a in wf-cc wf-opt opt-main5 clang; do stat "repro $a $r" st/stlf.$a; done; for a in o0 opt cl2; do stat "st $a $r" ./$a.st.0 --size 25 --verify --testset main; for s in arithmetic calls closures strings tables; do stat "$s $a $r" ./$a.lua.0 $s.lua; done; done; done
  for a in o0 opt cl2; do stat "rad $a 1" ./$a.rad.0 --rdi raddbg_c0g --out:$W/o.rdi --thread_count:1; done;;
wall1|wall2) m=x86-64; [ $k = wall2 ] && m=znver5; for O in -O2 -O3; do ./wf_bench --cpu 2 --reps 5 --bytes 9507037 --label "clang $O $m" --raw out/r2.$k$O.raw -- $C $O -march=$m $SF -o $W/c.o >> $o 2>&1; echo "# exit $?" >> $o; done
  ./wf_bench --cpu 2 --reps 31 --bytes 9507037 --label "ours -O2 $m" --raw out/r2.$k.ours.raw -- ./wf-opt -O2 --opt-strict -march=$m $SF -o $W/o.o >> $o 2>&1; echo "# exit $?" >> $o;;
al1|al2) q=${k#al}; T=(o0 opt optz cl3 cl3z); for r in 1 2 3; do for ((i=0;i<5;i++)); do a=${T[$(((i+r+q)%5))]}; taskset -c 2 ./$a.al.$q bench all 0 | sed "s/^/$a $q $r /" >> $o; done; done;;
sbal1|sbal2) A=(../opt.al.0 ../optz.al.0 clang.fma.al clang.nofma.al clangr.fma.al clangr.nofma.al ispc16.fma.al ispc32.fma.al ispc64.fma.al ispc16.nofma.al ispc32.nofma.al ispc64.nofma.al mlir.al); cd sb; n=${#A[@]}; [ $k = sbal2 ] && B=6 || B=0; for ((i=0;i<n;i++)); do a=${A[$(((i+B)%n))]}; b=${a##*/}; taskset -c 2 ./$a bench all 0 | sed "s/^/$b $k /" >> ../$o; done; cd ..;;
kern) for r in $(seq 120); do perf record -q -e cycles:k -c 100003 -o $W/p.data taskset -c 2 ./wf-opt -O2 --opt-strict $SF -o $W/a.o 2>> $W/err; perf script -i $W/p.data -F comm,ip,sym 2>> $W/err | awk '$1=="wf-opt"{print $3}' >> $W/syms; done; echo "# kernel cycles:k period 100003 runs 120 samples $(wc -l < $W/syms)" >> $o; sort $W/syms | uniq -c | sort -rn >> $o
  for r in $(seq 21); do stat "x" true; perf stat -x, -e cycles:u,cycles:k,instructions:u,branch-misses:u,page-faults -o $W/st taskset -c 2 ./wf-opt -O2 --opt-strict $SF -o $W/a.o; echo "cost opt $? $(grep -E 'cycles|instr|branch|faults' $W/st | cut -d, -f1 | tr '\n' ' ')" >> $o; perf stat -x, -e cycles:u,cycles:k,instructions:u,branch-misses:u,page-faults -o $W/st taskset -c 2 ./wf-cc $SF -o $W/b.o; echo "cost cc $? $(grep -E 'cycles|instr|branch|faults' $W/st | cut -d, -f1 | tr '\n' ' ')" >> $o; done;;
esac
echo "# end $(date -u +%FT%TZ)" >> $o; rm -rf $W
