# Compiles the corpora with the buster-opt named, strictly and with its own checks, and says how many units it refuses or crashes on.
B=$1; O=${2:-/dev/shm/corp}; mkdir -p $O; I=/tmp/claude-0/s/040322028272/scratchpad/inputs/corpus
{ for f in $I/sqlite/sqlite3.c $I/sqlite/shell.c; do echo "$f -I$I/sqlite -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION"; done
  for f in /tmp/claude-0/s/040322028272/scratchpad/inputs/lua/src/*.c; do echo "$f -DLUA_USE_POSIX -I$(dirname $f)"; done; } > $O/list
xargs -P 4 -L 1 sh -c 'f=$1; shift; '"$B"' --wf-opt -O2 -w --opt-verify --opt-strict -c $f "$@" -o '"$O"'/$(basename $f).o > '"$O"'/$(basename $f).log 2>&1 || echo "FAIL $f $(tail -1 '"$O"'/$(basename $f).log | cut -c1-200)"' x < $O/list; wc -l < $O/list
