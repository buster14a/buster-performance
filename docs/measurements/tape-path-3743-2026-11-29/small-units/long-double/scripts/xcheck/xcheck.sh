#!/bin/bash
# xcheck.sh BIN OUT [LIST]: every unit of the corpus's checker programs that the tape path's harness BIN writes an
# object for and that defines tested(): the object linked with the checker tests' harness (clang's build of
# check_test_program_harness, harness.c here) and with clang's build of the same unit whose globals are renamed
# oracle_NAME, as c_check_program_test.c makes its oracle; the harness runs tested() and oracle_tested() on the same
# inputs. A line a unit and mode in OUT/results.txt: unit, mode, verdict (same, DIFF, bail, no-tested, oracle-fail,
# link-fail, run-STATUS). With PRODUCT=1, BIN is the product (build/compiler), run as -c --tape; an object another
# path wrote counts as a bail.
bin=$(readlink -f "$1"); out=$(readlink -f "$2"); list=${3:-/home/user/work/gen2/corpus-tests.txt}
X=/home/user/work/xcheck; B=/home/user/buster
mkdir -p "$out"; rm -f "$out"/part-*
host="--predefines /home/user/work/front/predefines-host.h -isystem /usr/lib/llvm-23/lib/clang/23/include -isystem /usr/include/x86_64-linux-gnu -isystem /usr/include"
CF="-O0 -march=x86-64 -ffp-contract=off -fno-common -fsigned-char -Wno-unused-value -no-pie -w"
one() {
  src=$1; mode=$2; flag=""; [ "$mode" = no-pic ] && flag="--no-pic"
  d=/dev/shm/xcheck-$$-$BASHPID; rm -rf $d; mkdir -p $d
  verdict=""
  if [ -n "$PRODUCT" ]; then
    # The product: the driver's --tape, whose object says in .comment which path wrote it.
    (cd "$B" && timeout 20 "$bin" -c --tape -w -I"$(dirname "$src")" "$src" -o $d/checked.o > /dev/null 2>&1); st=$?
    if [ $st -eq 0 ] && ! readelf -p .comment $d/checked.o 2>/dev/null | grep -q "buster tape"; then st=1; fi
  else
    (cd "$B" && timeout 20 "$bin" $host -I"$(dirname "$src")" $flag "$src" -o $d/checked.o > /dev/null 2>&1); st=$?
  fi
  if [ $st -ne 0 ] || [ ! -s $d/checked.o ]; then verdict=bail
  elif ! grep -q "tested" "$B/$src" 2>/dev/null && ! grep -q "tested" "$src" 2>/dev/null; then verdict=no-tested
  else
    full=$src; [ -f "$B/$src" ] && full=$B/$src
    nm -g --defined-only $d/checked.o | awk '$3 ~ /^[A-Za-z_][A-Za-z0-9_]*$/ { printf "#define %s oracle_%s\n", $3, $3 }' > $d/oracle.c
    if ! grep -q "define tested " $d/oracle.c; then verdict=no-tested
    else
      cat "$full" >> $d/oracle.c
      ok=0
      for std in gnu17 gnu23; do
        if clang -std=$std $CF -I"$(dirname "$full")" -c $d/oracle.c -o $d/oracle.o > $d/cerr 2>&1; then ok=1; break; fi
      done
      if [ $ok -eq 0 ]; then verdict=oracle-fail
      elif ! clang $CF $X/harness-signed.o $d/oracle.o $d/checked.o -lm -latomic -o $d/run > $d/lerr 2>&1; then verdict=link-fail
      else
        timeout 20 $d/run > $d/out 2> $d/err; rs=$?
        if [ $rs -eq 0 ]; then verdict=same; elif [ $rs -eq 1 ]; then verdict="DIFF $(head -1 $d/err | tr ' ' '_')"; else verdict="run-$rs"; fi
      fi
    fi
  fi
  rm -rf $d
  echo "$src $mode $verdict"
}
export -f one; export bin host B X CF PRODUCT
for mode in pic ${PRODUCT:+skip} no-pic; do
  [ "$mode" = skip ] && break   # the product's -c has one mode
  xargs -a "$list" -P 4 -n 32 bash -c 'for s in "$@"; do one "$s" '$mode'; done' _ > "$out/part-$mode"
done
cat "$out"/part-* | sort > "$out/results.txt"
awk '{ s[$3] += 1 } END { for (k in s) printf "%s: %d  ", k, s[k]; print "" }' "$out/results.txt"
