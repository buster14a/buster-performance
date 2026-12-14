#!/bin/bash
# m3.sh: after m1.sh's runs, one profile each of homes1's musl workload and Lua calls script (and direct's and tape's
# musl again, in the same hold), to read where homes1's cycles go against the direct path's build.
set -uo pipefail
S=/tmp/3820-claude-g1/homes/scripts
W=/tmp/3820-claude-g1/homes
until grep -q '^done' $W/m1.log; do sleep 60; done
SYMBOLS="__libc_malloc_impl get_meta alloc_slot enframe __libc_free sift trinkle" $S/profile.sh musl direct tape homes1
SYMBOLS="luaV_execute luaD_precall" $S/profile.sh calls tape homes1
echo done
