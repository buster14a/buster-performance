#!/bin/bash
# bp-final.sh: the record's measurements on the 9700X, each run under the lock (bp-run.sh), into results/.
cd ~/buster-fast-bench/3703-claude-step2
mkdir -p results
{ date -u +%FT%TZ; uname -n; uptime; echo "busiest processes:"; ps -eo pcpu,pid,etimes,comm --sort=-pcpu | head -8; } > results/host.txt 2>&1
./bp-run.sh "final: the vector passes" ./machine-final time dumps/sqlite 31 > results/time-vector.txt 2>&1
./bp-run.sh "final: the vector passes by pass and by body size" ./machine-final time dumps/sqlite 31 --split --sizes > results/time-vector-split.txt 2>&1
./bp-run.sh "final: the reference path" ./machine-final time dumps/sqlite 31 --split --reference > results/time-reference.txt 2>&1
./bp-run.sh "final: counters of the vector passes" perf stat -e cycles:u,instructions:u,ex_ret_brn_misp:u,ex_ret_brn_ind_misp:u,l1-dcache-load-misses:u,ls_dmnd_fills_from_sys.local_l2:u,ls_dmnd_fills_from_sys.local_ccx:u,ls_dmnd_fills_from_sys.dram_io_all:u,ls_bad_status2.stli_other:u,de_no_dispatch_per_slot.no_ops_from_frontend:u,de_no_dispatch_per_slot.backend_stalls:u,de_src_op_disp.all:u ./machine-final time dumps/sqlite 201 > results/counters-vector.txt 2>&1
./bp-run.sh "final: counters of the reference path" perf stat -e cycles:u,instructions:u,ex_ret_brn_misp:u,ex_ret_brn_ind_misp:u,l1-dcache-load-misses:u,ls_dmnd_fills_from_sys.local_l2:u,ls_dmnd_fills_from_sys.local_ccx:u,ls_bad_status2.stli_other:u,de_no_dispatch_per_slot.no_ops_from_frontend:u,de_no_dispatch_per_slot.backend_stalls:u,de_src_op_disp.all:u ./machine-final time dumps/sqlite 201 --reference > results/counters-reference.txt 2>&1
./bp-run.sh "final profile, cycles" perf record -q -e cycles:u -c 20011 -o final.perf ./machine-final-prof time dumps/sqlite 201 > /dev/null 2> results/profile-lock-cycles.txt
perf report -i final.perf --stdio --no-children --sort symbol --percent-limit 0.3 2>/dev/null | grep -v "^#" | sed '/^$/d' > results/profile-cycles.txt
./bp-run.sh "final profile, mispredicted branches" perf record -q -e branch-misses:u -c 2003 -o final-bm.perf ./machine-final-prof time dumps/sqlite 201 > /dev/null 2> results/profile-lock-mispredictions.txt
perf report -i final-bm.perf --stdio --no-children --sort symbol --percent-limit 0.3 2>/dev/null | grep -v "^#" | sed '/^$/d' > results/profile-mispredictions.txt
./bp-run.sh "final profile, instructions" perf record -q -e instructions:u -c 50021 -o final-in.perf ./machine-final-prof time dumps/sqlite 201 > /dev/null 2> results/profile-lock-instructions.txt
perf report -i final-in.perf --stdio --no-children --sort symbol --percent-limit 0.3 2>/dev/null | grep -v "^#" | sed '/^$/d' > results/profile-instructions.txt
{ date -u +%FT%TZ; uptime; } >> results/host.txt
echo done > results/DONE
