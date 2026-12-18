#!/bin/bash
# 5397: daemon edit1-exact parity and --incremental runs, base vs head, on the census objects.
set -u
W=$HOME/buster-fast-bench/5397-claude
C=$HOME/buster-fast-bench/census-5253-5255-5292/work
cd $W || exit 1
mkdir -p obj
for f in sqlite3 shell raddbg radbin lnk; do cp $C/obj_stock/$f.o obj/$f.o; done
mkrsp() { # name out
  sed -e "s#$C/obj_stock/#$W/obj/#g" -e "s#^$C/exe/bld_stock/.*#$2#" $C/rsp/$1_stock.rsp > $W/$1.$3.rsp
}
edit_byte() { # file pattern replacement-char-offset-in-pattern
  local off
  off=$(grep -obUaF "$2" "$1" | head -1 | cut -d: -f1)
  [ -n "$off" ] || { echo "pattern $2 not in $1"; return 1; }
  printf "$4" | dd of="$1" bs=1 seek=$((off + $3)) conv=notrunc status=none
}
for ld in base head; do
  LD=$W/ld-$ld
  for inc in plain incremental; do
    X=""; [ $inc = incremental ] && X="--incremental"
    for prog in sqlite3_shell radbin lnk raddbg; do
      for f in sqlite3 shell raddbg radbin lnk; do cp $C/obj_stock/$f.o obj/$f.o; done
      out=$W/out/$ld-$inc-$prog; mkdir -p $W/out; rm -f $out.d $out.f
      mkrsp $prog $out.d d; mkrsp $prog $out.f f
      S=$W/sock.$ld; rm -f $S
      $LD --daemon --socket $S > $W/out/daemon-$ld-$inc-$prog.log 2>&1 &
      DP=$!
      for i in $(seq 100); do [ -S $S ] && break; sleep 0.05; done
      $LD --socket $S $X @$W/$prog.d.rsp > $W/out/seed.log 2>&1; seed=$?
      case $prog in
        sqlite3_shell) edit_byte obj/shell.o "SQLite version" 7 "V" ;;
        radbin) edit_byte obj/radbin.o "radbin" 0 "R" ;;
        lnk) edit_byte obj/lnk.o "Usage" 0 "u" ;;
        raddbg) edit_byte obj/raddbg.o "raddbg" 0 "R" ;;
      esac
      touch obj/*.o
      $LD --socket $S $X @$W/$prog.d.rsp > $W/out/edit.log 2>&1; edit=$?
      $LD $X @$W/$prog.f.rsp > $W/out/fresh.log 2>&1; fresh=$?
      $LD --stop --socket $S > /dev/null 2>&1; wait $DP 2>/dev/null
      diff=$(cmp -l $out.d $out.f 2>/dev/null | wc -l)
      run=""
      if [ $prog = sqlite3_shell ]; then
        r=$(echo 'select 21+21;' | timeout 10 $out.d 2>&1); rc=$?
        run="run_rc=$rc out=$r"
      fi
      echo "$ld $inc $prog: seed=$seed edit=$edit fresh=$fresh differing_bytes=$diff $run"
    done
  done
done
