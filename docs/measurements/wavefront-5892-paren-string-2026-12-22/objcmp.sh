#!/bin/bash
# objcmp.sh: the objects wf_gates (--keep-tmp) built with main's drivers and with the head's, in $S/g-base-* and $S/g-head-*
S=${S:?a scratch directory}
cmpd()
{
    n=0; d=0; m=0
    while IFS= read -r f; do
        n=$((n + 1))
        if [ ! -e "$2/$f" ]; then m=$((m + 1)); elif ! cmp -s "$1/$f" "$2/$f"; then d=$((d + 1)); echo "  differs: $f"; fi
    done < <(cd "$1" && find $4 -name "$5")
    echo "$3: $n objects, $d differ, $m missing"
}
cmpd $S/g-base-ctest_musl $S/g-head-ctest_musl c-testsuite "ct_batch ct_single" '*.o'
cmpd $S/g-base-ctest_musl $S/g-head-ctest_musl musl "musl_b musl_s" '*.o'
cmpd $S/g-base-rad $S/g-head-rad_tile RAD "." 'rad_*_wf.o'
cmpd $S/g-base-sqlite_lua $S/g-head-self_sqlite_lua SQLite "." 's*_wf.o'
cmpd $S/g-base-sqlite_lua $S/g-head-self_sqlite_lua Lua "$(cd $S/g-base-sqlite_lua && ls -d *lua*/ | grep -v c0)" '*.o'
