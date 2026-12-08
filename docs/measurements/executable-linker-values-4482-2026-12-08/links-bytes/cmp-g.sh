#!/bin/bash
# cmp-g.sh: Lua 5.4.8 (its interpreter's units) with -g as a static executable, a static PIE and a dynamic PIE by
# rf/compiler-main and rf/compiler-head (Develop builds of main 14a44cc8 and the head), each run on print(6*7).
S=/tmp/claude-0/s/663680519103/scratchpad
cd $S/dl/lua/lua-5.4.8/src && for n in main head; do mkdir -p $S/rf/cmpg/$n; for mode in static static-pie dynamic; do flag=; [ $mode = static ] && flag=-static; [ $mode = static-pie ] && flag=-static-pie; XDG_CACHE_HOME=$S/rf/cmpg/$n/cache $S/rf/compiler-$n -g $flag -DLUA_USE_POSIX -o $S/rf/cmpg/$n/lua-g-$mode $(ls *.c | grep -v '^luac.c$') -lm > $S/rf/cmpg/$n/lua-g-$mode.log 2>&1; echo "$n $mode $? $($S/rf/cmpg/$n/lua-g-$mode -e 'print(6*7)')"; done; done
