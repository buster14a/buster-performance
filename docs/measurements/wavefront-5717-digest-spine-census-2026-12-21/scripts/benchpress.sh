set -u
cd ~/buster-fast-bench/pp-arch-census
export CLANG=$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang
export PATH=$(dirname $CLANG):$PATH
R=~/buster-fast-bench/5270-agy/inputs
case $1 in
  build) $CLANG -O2 -g -march=znver5 -Wall -Wextra ppspine.c -o ppspine 2>&1 | grep -E "error" | head; sha256sum ppspine.c; $CLANG --version | head -1 ;;
  validate) ./census.sh validate $R out sqlite3 lua33 raddbg radbin lnk ;;
  census) ./census.sh census $R out ;;
  bench) PIN="taskset -c 2" ./census.sh bench $R out > out/bench.log 2>&1; grep -c cycles out/bench.log ;;
esac
