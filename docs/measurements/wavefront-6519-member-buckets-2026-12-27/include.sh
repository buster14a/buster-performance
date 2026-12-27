#!/bin/bash
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
set -euo pipefail
where=$(mktemp -d "$RUN/headers.XXXXXXXX")
cd "$where"
values=$ROOT/tests/wavefront/values
flags=(-isystem "$(clang -print-resource-dir)/include" -I"$values" -I"$REC")
for name in memb_sat lazy_member tag_scope open_array_types scope; do
    printf '#include "%s.c"\n' "$name" >tiny.c
    main=("$values/${name}_main.c")
    types=(plain)
    if [[ $name = scope ]]; then main=(); fi
    if [[ $name = scope || $name = open_array_types ]]; then types+=(sized); fi
    for option in "${types[@]}"; do
        options=()
        if [[ $option = sized ]]; then options=(-DOA_SIZED -DBUSTER_SIZED); fi
        printf '%s %s\n' "$name" "$option"
        clang -O2 -I"$values" -I"$REC" "${options[@]}" tiny.c "${main[@]}" -o ref
        ./ref >reference
        gcc -O2 -I"$values" -I"$REC" "${options[@]}" tiny.c "${main[@]}" -o ref
        ./ref >witness
        cmp witness reference
        for arm in od of cd cf; do
            echo "$arm"
            "$RUN/pads/$arm-0" -MD -MF tiny.d "${flags[@]}" "${options[@]}" -c tiny.c -o tiny.o 2>diagnostics
            if [[ $arm = od ]]; then
                cp tiny.d want.d
                cp diagnostics want.log
                if [[ $option = plain ]]; then cp tiny.o want.o; fi
            fi
            cmp tiny.o want.o
            cmp tiny.d want.d
            cmp diagnostics want.log
            grep -q "$name.c" tiny.d
            clang -no-pie tiny.o "${main[@]}" -o witness.exe
            ./witness.exe >witness
            cmp witness reference
            "$RUN/bin/count-$arm" -MD -MF tiny.d "${flags[@]}" "${options[@]}" -c tiny.c -o tiny.o 2>counts
            cmp tiny.o want.o
            cmp tiny.d want.d
            cat counts
        done
        sha256sum tiny.o reference
    done
done
for arm in od of cd cf; do
    echo stale >tiny.o
    echo stale >tiny.d
    rc=0
    "$RUN/pads/$arm-0" -MD -MF tiny.d "${flags[@]}" -DBUSTER_MISSING -c tiny.c -o tiny.o 2>diagnostics || rc=$?
    test "$rc" = 1 && test ! -f tiny.o && test ! -f tiny.d && test -s diagnostics || exit 1
    if [[ $arm = od ]]; then cp diagnostics want.log; fi
    cmp diagnostics want.log
done
cat diagnostics
echo 'PASS objects, diagnostics, depfiles, replay and run witnesses'
