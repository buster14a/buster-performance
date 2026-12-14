#!/bin/bash
# run.sh SEED NFILES [extra flags]: multi-file --lanes 1 vs separate compiles vs clang (run dump)
C=/home/user/buster/build/tapehunt/compiler-release
seed=$1; n=$2; shift 2
W=$(mktemp -d ${TMPDIR:-/tmp}/lanes.XXXXXX)
python3 /home/user/buster/build/tapehunt/driver/lanes/gen.py $seed $n $W
cd $W
mkdir multi single clang nt
files=$(ls u*.c | sort -V)
echo 'void dump(void); int main(void){ dump(); return 0; }' > main_.c
clang -c main_.c -o main_.o 2>/dev/null
( cd multi; for f in $files; do ln -s ../$f .; done; ln -s ../hd .; BUSTER_TEST_TAPE_BAILS=$W/multi/bails $C -c --lanes 1 -Ihd "$@" $files 2> err; echo $? > rc )
bad=0
for f in $files; do
  b=${f%.c}
  ( cd single; ln -s ../$f .; [ -e hd ] || ln -s ../hd .; $C -c -Ihd "$@" $f 2> $b.err; echo $? > $b.rc )
  ( cd nt; ln -s ../$f .; [ -e hd ] || ln -s ../hd .; $C -c --no-tape -Ihd "$@" $f 2> $b.err; echo $? > $b.rc )
  ( cd clang; ln -s ../$f .; [ -e hd ] || ln -s ../hd .; clang -w -c -Ihd "$@" $f 2> $b.err; echo $? > $b.rc )
  ks=n; km=n
  [ -f single/$b.o ] && readelf -p .comment single/$b.o 2>/dev/null | grep -q 'buster tape' && ks=y
  [ -f multi/$b.o ] && readelf -p .comment multi/$b.o 2>/dev/null | grep -q 'buster tape' && km=y
  st=ok
  if [ -f single/$b.o ] && [ -f multi/$b.o ]; then
    if [ $ks = y ] && [ $km = y ] && ! cmp -s single/$b.o multi/$b.o; then st="BYTES-DIFFER"; fi
  elif [ -f single/$b.o ] || [ -f multi/$b.o ]; then st="EXISTENCE-DIFFERS"; fi
  [ $ks != $km ] && st="$st KEPT-DIFFERS($ks/$km)"
  # semantic: run
  for v in multi single nt clang; do
    if [ -f $v/$b.o ]; then clang $v/$b.o main_.o -o $v/$b.exe 2>/dev/null && ./$v/$b.exe > $v/$b.out 2>&1; else echo "NOOBJ" > $v/$b.out; fi
  done
  cmp -s multi/$b.out clang/$b.out || { if [ -f clang/$b.o ] && [ -f multi/$b.o ]; then st="$st RUN-DIFFERS-CLANG"; fi; }
  cmp -s multi/$b.out single/$b.out || st="$st RUN-DIFFERS-SINGLE"
  cmp -s nt/$b.out single/$b.out || st="$st NT-VS-SINGLE"
  ca=n; [ -f clang/$b.o ] && ca=y; ma=n; [ -f multi/$b.o ] && ma=y
  [ $ca != $ma ] && st="$st ACCEPT(clang=$ca,multi=$ma)"
  [ "$st" != ok ] && { echo "seed=$seed $b: $st  [$W]"; bad=1; }
done
# stderr compare multi vs. concatenated singles
cat $(for f in $files; do echo single/${f%.c}.err; done) > single/all.err
cmp -s single/all.err multi/err || { echo "seed=$seed STDERR multi vs singles differ [$W]"; bad=1; }
echo "seed=$seed done kept=$(grep -l 'buster tape' multi/*.o 2>/dev/null | wc -l)/$n rc=$(cat multi/rc) bad=$bad dir=$W"
