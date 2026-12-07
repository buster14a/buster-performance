#!/bin/bash
# ev3.sh NAME...: benchmark-import --units 2048 (the program cases 32 times the default, so that they are nearly all
# of the readers' work) sampled twice per compiler-NAME, a hold of the lock each: instructions at one in 400009 and
# cycles at one in 100003. obj/ev3-NAME-EVENT.{data,out}, and per address of the readers' functions the samples and
# the innermost source line (obj/ev3-NAME-EVENT.lines: count, address, file:line).
set -uo pipefail
cd ~/buster-fast-bench/3453-index-claude-fable || exit 1
export EXCLUSIVE_OWNER=claude-fable-3453 EXCLUSIVE_TITLE='one object reader' EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3453
rm -f ev3.status
for name in "$@"; do
    for spec in instructions:400009 cycles:100003; do
        event=${spec%%:*}; period=${spec##*:}
        (cd tree-o4 && ~/buster-fast-bench/exclusive.sh timeout -k 5 200 perf record -q -o ../obj/ev3-$name-$event.data -e $event:u -c $period \
            env BUSTER_TEST_HOST_BUSY=0 taskset -c 2 ../compiler-$name benchmark-import --units 2048 > ../obj/ev3-$name-$event.out 2>&1)
        perf script -i obj/ev3-$name-$event.data -F ip,sym 2>/dev/null | grep -E ' import_(object|object_vector|vector_fixups)$' | awk '{c[$1]+=1} END {for (k in c) print c[k], k}' | sort -rn > obj/ev3-$name-$event.ips
        awk '{print $2}' obj/ev3-$name-$event.ips | llvm-addr2line -e compiler-$name > obj/ev3-$name-$event.where
        paste -d' ' obj/ev3-$name-$event.ips obj/ev3-$name-$event.where > obj/ev3-$name-$event.lines
        perf report --stdio --sort symbol -n -i obj/ev3-$name-$event.data 2>/dev/null | grep -E '%' | head -n 14 > obj/ev3-$name-$event.syms
    done
done
echo done > ev3.status
