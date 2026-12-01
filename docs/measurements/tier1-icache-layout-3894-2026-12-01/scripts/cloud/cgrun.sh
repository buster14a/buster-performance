#!/bin/bash
# cgrun.sh EXE OUT: speedtest1 under callgrind with per-instruction counts, from a fresh database on tmpfs.
d=$(mktemp -d /dev/shm/stcg.XXXXXX); mkdir -p $d/tmp
cd $d && SQLITE_TMPDIR=$d/tmp valgrind --tool=callgrind --dump-instr=yes --callgrind-out-file=$2 $1 --shrink-memory --reprepare --stats --journal wal --size 5 --heap 40000000 64 --testset mix1 s.db > /dev/null 2> $2.err
echo "exit $?" >> $2.err
rm -rf $d
