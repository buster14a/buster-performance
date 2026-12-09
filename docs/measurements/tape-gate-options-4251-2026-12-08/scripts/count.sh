W=$HOME/buster-fast-bench/4251-gate-claude
T=/tmp/4251-gate-claude
export EXCLUSIVE_OWNER=4251-gate-claude EXCLUSIVE_TITLE="buster#4251: G2 experiments (the plain -c sqlite3.c)" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/4251
CORPUS=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
for H in "$@"; do
  C=$(ls -d $T/$H*/build/compiler | head -1)
  cmd="$C -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I$CORPUS/sqlite -I$W/inputs -c $CORPUS/sqlite/sqlite3.c -o $T/count.o"
  $HOME/buster-fast-bench/exclusive.sh bash -c "for i in \$(seq 0 11); do perf stat -x, -e instructions:u -- taskset -c 2 $cmd 2>&1 >/dev/null | grep instructions; done" > $T/count.$H 2>&1
  echo "$H $(tail -11 $T/count.$H | cut -d, -f1 | sort -n | sed -n 6p) min=$(tail -11 $T/count.$H | cut -d, -f1 | sort -n | head -1) max=$(tail -11 $T/count.$H | cut -d, -f1 | sort -n | tail -1)"
done
