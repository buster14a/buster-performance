#!/usr/bin/env bash
# benchpress side: the call script's sweep: distance between writing and running, reused ring against fresh memory, and what the core counts.
D="$HOME/buster-fast-bench/4961-ceiling-claude"; cd "$D"
one() { for i in 1 2 3; do env RAW0=$R0 RAW1=$R1 taskset -c 2 proto/skel trace/sqlite.wfr "$@"; done | sort -t: -k2 | sed -n 2p; }
echo "raw0 bp_de_redirect, raw1 bp_redirects.resync"
R0=0x91 R1=0x19f
one c 0 4096 1 0
for ch in 64 256 800 2400 6000 12000; do one d 0 $ch 1 0; done
for ch in 256 4096 1000000; do one d 0 $ch 1 1; done
echo "raw0 op_cache_miss, raw1 instruction_cache_miss"
R0=0x20000048f R1=0x10000188e
one c 0 4096 1 0; one d 0 2400 1 0; one d 0 1000000 1 1
echo "generator alone (rdtsc)"; for ch in 800 4096; do GEN=1 taskset -c 2 proto/skel trace/sqlite.wfr d 0 $ch 1 0; done
echo "second and later passes over the same stream"; taskset -c 2 proto/skel trace/sqlite.wfr c 0 4096 6 0 | tail -2; taskset -c 2 proto/skel trace/sqlite.wfr a 0 4096 6 0 | tail -1; taskset -c 2 proto/skel trace/sqlite.wfr d 0 1000000 6 1 | tail -1
