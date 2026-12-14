#!/usr/bin/env bash
# final.sh: counters without multiplexing for the costly shapes and for sqlite3.c, and where sqlite3.c's loads fail
# to forward (ls_bad_status2.stli_other), by symbol and 64-byte bucket.
cd -- "$(dirname -- "$0")"
export EXCLUSIVE_OWNER=claude-tape-probes EXCLUSIVE_TITLE='tape path scaling probes' EXCLUSIVE_LINK=https://claude.ai/code/session_01TiDLntrHihLRyddv51fbsu
X=~/buster-fast-bench/exclusive.sh
C=./compiler-5edd8062.baked
work=/dev/shm/tape-probes-claude; mkdir -p "$work"
S=/var/lib/buster-9700x/corpora/preprocessor-391e729af658/sqlite
F="-w -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I$S"
export BUSTER_EXIT_HELPER=0
E=instructions:u,cycles:u,branch-misses:u,ls_bad_status2.stli_other:u
: > final-ctr.tsv
counters()
{
    for k in "$@"; do
        kind=${k%%:*}; n=${k##*:}
        ./gen "$kind" "$n" > "$work/$kind.c"
        timeout -k 2 40 perf stat -x, -r 3 -e $E -o "$work/stat.txt" -- taskset -c 2 $C -c -w "$work/$kind.c" -o "$work/out.o" > /dev/null 2>&1
        awk -F, -v k="$kind" -v n="$n" '$1 ~ /^[0-9]/ { e = $3; sub(/:u$/, "", e); printf "%s\t%s\t%s\t%.3f\t%s\n", k, n, e, $1 / n, $5 }' "$work/stat.txt" >> final-ctr.tsv
        rm -f "$work/$kind.c"
    done
}
export -f counters; export C work E
$X timeout -k 5 150 bash -c 'counters assign_pos:200000 assign_neg:200000 zero_assign:200000 null_assign:200000 printf_plain:100000 puts_str:100000 user_str:100000 fnptr_table:200000 addr_table:200000 const_use:200000 local_use:200000 cast_plain:200000 cast_none:200000 sizeof_array:100000 block_plain:200000 block_decl:200000 ifs:200000 calls4:100000 returns:50000'
$X timeout -k 5 100 bash -c "timeout -k 2 40 perf stat -x, -r 10 -e $E -o $work/stat.txt -- taskset -c 2 $C $F -c $S/sqlite3.c -o $work/out.o > /dev/null 2>&1; awk -F, '\$1 ~ /^[0-9]/ { printf \"sqlite3.c\t1\t%s\t%s\t%s\n\", \$3, \$1, \$5 }' $work/stat.txt >> final-ctr.tsv"
$X timeout -k 5 100 bash -c "for run in 1 2 3; do timeout -k 2 30 perf record -q -e ls_bad_status2.stli_other:u -c 199 -o $work/perf.\$run.data -- taskset -c 2 $C $F -c $S/sqlite3.c -o $work/out.o > /dev/null 2>&1; timeout -k 2 60 perf script -i $work/perf.\$run.data -F ip,sym,symoff 2>/dev/null; done | awk '{ split(\$2, p, \"+\"); off = strtonum(p[2]); s[p[1]] += 1; b[sprintf(\"%s+0x%x\", p[1], int(off / 64) * 64)] += 1; t += 1 } END { printf \"%d samples\n\", t; for (k in s) printf \"S %6d %5.1f%% %s\n\", s[k], 100 * s[k] / t, k; for (k in b) printf \"B %6d %5.1f%% %s\n\", b[k], 100 * b[k] / t, k }' | sort -k1,1 -k2,2nr > final-stli.txt; rm -f $work/perf.*.data"
$X timeout -k 5 120 bash -c "IPS_TOP=60 ./uips.sh $C ~/buster-fast-bench/4250-claude/lists/sqlite.A sqlite3.c -w > final-sqlite-profile.txt 2>&1"
echo done > final.done
