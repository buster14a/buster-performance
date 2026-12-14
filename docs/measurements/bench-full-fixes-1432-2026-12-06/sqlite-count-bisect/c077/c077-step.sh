sqlite="${BUSTER_MEASUREMENT_CORPUS:-/var/lib/buster-9700x/corpora/preprocessor-391e729af658}/sqlite"
printf '%s  %s\n' 0a409f1633283fa31a9126b11fbfd64a1991c5d30defad07e5745d4667f5e23d "$sqlite/sqlite3.c" | sha256sum --check
echo "nmi_watchdog=$(cat /proc/sys/kernel/nmi_watchdog) $(date -u +%FT%TZ)"
taskset -c 2 ./build/compiler measure-compile --runs 3 --instructions-baseline tools/ci/compile-instructions.txt -- \
  -c -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE "-I$sqlite" "$sqlite/sqlite3.c"
