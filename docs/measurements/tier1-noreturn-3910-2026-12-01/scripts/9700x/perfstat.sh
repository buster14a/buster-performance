#!/usr/bin/env bash
# perfstat.sh (after #3895's idiv2/perf-stat-arithmetic.txt): arithmetic.lua by base's and head's executables of orders
# 0, 5 and 11, three runs each, alternated, pinned to CPU 2, one hold: user cycles and instructions, front-end-empty
# dispatch slots, ops dispatched from the decoders and from the op cache, op-cache misses, and mispredicted branches.
set -u
. $(dirname $0)/common.sh
mkdir -p $W/perfstat && cd $W/perfstat || exit 1
E=cycles:u,instructions:u,de_no_dispatch_per_slot.no_ops_from_frontend:u,de_src_op_disp.x86_decoder:u,de_src_op_disp.op_cache:u,op_cache_hit_miss.op_cache_miss:u,ex_ret_brn_misp:u
$L timeout -k 5 300 bash -c "head -1 /var/lib/buster-9700x/owner; cat /proc/loadavg; cd $I/lua; for k in 1 2 3; do for o in 0 5 11; do for t in base head; do taskset -c 2 perf stat -x, -e $E -o $W/perfstat/one.txt $W/exe/lua-\$t-o\$o arithmetic.lua > /dev/null 2>&1; echo \"\$t o\$o \$(awk -F, '/^[0-9]/ { n = \$3; sub(/:u\$/, \"\", n); sub(/^.*\\./, \"\", n); printf \"%s=%s \", n, \$1 }' $W/perfstat/one.txt)\"; done; done; done" > perf-stat-arithmetic.txt 2>&1
echo "$(date -u +%FT%TZ) perfstat exit $?" >> $W/chain.log
