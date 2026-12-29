# pairs.sh ROUNDS EDITS-BASE EDITS-HEAD NUMBER...: the timed edit of import.c, main and each number in turn, forwards and backwards.
export PATH=$(ls -d ~/.cache/buster/toolchain/*/llvm-23.1.4)/bin:$PATH; r=$1 b=$2 h=$3; shift 3
for i in $(seq $r); do
  L="main $*"; [ $((i % 2)) = 0 ] && L=$(echo $L | tr ' ' '\n' | tac | tr '\n' ' ')
  for n in $L; do if [ $n = main ]; then python3 -I parttime.py base $b bench-import 1 90 | tail -1 | awk '{print "main",$10}'; else python3 -I parttime.py head $h bench-import 1 $n | tail -1 | awk '{print $1,$10}'; fi; done
done
