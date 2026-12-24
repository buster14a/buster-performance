#!/bin/bash
# final.sh NAME [PART...]: the checks of a head that wf_gates doesn't make. NAME is a worktree with binaries in $S/bin/NAME; BASE those of its base.
# Parts: tables san size objects. All of them without PART.
S=/tmp/claude-0/s/895168080754/scratchpad; N=$1; shift; B=$S/bin/$N; M=$S/bin/${BASE:-base2}; T=$S/$N; O=$S/final-$N; mkdir -p $O; P=${*:-tables san size objects}
for part in $P; do case $part in
tables)
  for t in errmat errmat2 bimat lazymat bodyunits casemat vlrows bigdims limits; do python3 $S/tools/$t.py $B/wf-cc $B/wf-opt $M/wf-opt > $O/$t.txt 2>&1; echo "== $t: $(wc -l < $O/$t.txt) lines"; tail -4 $O/$t.txt | cut -c1-230; done
  python3 $S/tools/onlyopt.py $B/wf-cc $B/wf-opt > $O/onlyopt.txt 2>&1; echo "== onlyopt"; tail -2 $O/onlyopt.txt | cut -c1-300 ;;
san)
  cd $T; $S/tools/san1.sh $T $B/wf-opt-san 2>&1 | tail -3; export ASAN_OPTIONS=detect_leaks=0
  for s in errors names references; do $S/bin/wf_gates-$N --fixture $s $B/wf-cc $(command -v clang) $B/wf-opt-san > $O/san-$s.txt 2>&1; echo "== san $s exit $?: $(tail -1 $O/san-$s.txt | cut -c1-160)"; done
  python3 $S/tools/sansweep.py $B/wf-opt-san ${SAN_N:-4000} ${SEED:-77} > $O/sansweep.txt 2>&1; echo "== sansweep"; tail -3 $O/sansweep.txt | cut -c1-300 ;;
size)
  for x in $N ${BASE:-base2}; do $S/tools/ccobj.sh $S/$x $O/$x-cc.o tools/wavefront/wf_cc.c; $S/tools/ccobj.sh $S/$x $O/$x-opt.o tools/wavefront/wf_opt_cc.c; done
  cmp $O/$N-cc.o $O/${BASE:-base2}-cc.o && echo "wf_cc.o identical"; for x in $N ${BASE:-base2}; do echo "$x: .text.wf_opt_b1 $(size -A $O/$x-opt.o | awk '$1==".text.wf_opt_b1"{print $2}') bytes, vzeroupper $(objdump -d -j .text.wf_opt_b1 $O/$x-opt.o | grep -c vzeroupper)"; done ;;
objects)
  C=/home/user/buster/build/one-reader/corpus3/sqlite; for l in 1 2 3 s; do for x in $B $M; do $x/wf-opt -O$l -w -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -I$C -c $C/sqlite3.c -o $O/sq.$(basename $x).o; done; cmp $O/sq.$N.o $O/sq.$(basename $M).o && echo "sqlite3 -O$l same"; done
  $S/tools/same.sh $N $B/wf-opt $M/wf-opt 2>&1 | grep -v "^$"
  for l in -O1 -O2; do echo "== fixtures $l"; $S/tools/fixtures-same.sh $T $O/fx $B/wf-opt $M/wf-opt $l | cut -c1-200; done ;;
esac; done
