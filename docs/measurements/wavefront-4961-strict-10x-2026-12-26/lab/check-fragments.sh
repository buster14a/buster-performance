#!/usr/bin/env bash
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Use from a new copy after BUILD.md, with the two buster revisions available to Git.
set -euo pipefail
export LC_ALL=C
mapfile -d '' -t zen < zen5
read -r -a flags < <(sed -n 's/^buster-wf-cc compile //p' ../buster/tools/wavefront/drivers.flags)
read -r -a link < <(sed -n 's/^buster-wf-cc link //p' ../buster/tools/wavefront/drivers.flags)
mkdir -p bin data obj asm raw matched pads tables tests
mkdir -p tipshort
git -C ../buster archive 4c8614574ffbb68406847cc30f30af8c9c2927c1 src tools/wavefront | tar xf - -C tipshort
cmp tipshort/tools/wavefront/drivers.flags ../buster/tools/wavefront/drivers.flags
clang "${zen[@]}" "${flags[@]}" -Itipshort/src -Itipshort/tools/wavefront tipshort/tools/wavefront/wf_cc.c -o bin/wf-later "${link[@]}"
sha256sum bin/wf-later
(
set -euo pipefail
clang -std=gnu11 -Wall -Wextra -Werror -O2 lab/fragments.c -o bin/fragments
mkdir -p testout tests
here=$PWD
cd "$(mktemp -d "$here/testout/fragment-XXXXXX")"
mkfifo piece.c
"$here/bin/fragments" >regular.c
printf 'compiler\tcase\twriter\tcapacity\tsent\texit\tfirst\tlast\n' >"$here/tests/fragments.tsv"
for cc in "$here"/bin/{buster-wf-cc,folio,sleeve,region,weave,berth,separate,adrift} clang gcc; do
    for inpath in regular.c piece.c; do
        writer=0
        printf '%s\t%s\n' -1 8192 >size
        if test "$inpath" = piece.c; then
            "$here/bin/fragments" >piece.c 2>size &
            child=$!
        fi
        status=0
        "$cc" -c "$inpath" -o sample.o || status=$?
        if test "$inpath" = piece.c; then wait "$child" || writer=$?; fi
        test "$writer" -le 1
        test "$status" = 0
        nm --defined-only sample.o >symbols
        counts=$(awk '$3=="first"{a++} $3=="last"{b++} END{printf "%d\t%d",a,b}' symbols)
        printf '%s\t%s\t%d\t%s\t%d\t%s\n' "$(basename "$cc")" "$inpath" "$writer" "$(cat size)" "$status" "$counts" >>"$here/tests/fragments.tsv"
    done
done
cat "$here/tests/fragments.tsv"
)
(
set -euo pipefail
clang -std=gnu11 -Wall -Wextra -Werror -O2 lab/fragments.c -o bin/fragments
mkdir -p testout tests
here=$PWD
cd "$(mktemp -d "$here/testout/fragment-XXXXXX")"
mkfifo piece.c
"$here/bin/fragments" >regular.c
printf 'compiler\tcase\twriter\tcapacity\tsent\texit\tfirst\tlast\n' >"$here/tests/latest-fragments.tsv"
for cc in "$here"/bin/{buster-wf-cc,wf-later,drain,tidal} clang gcc; do
    for inpath in regular.c piece.c; do
        writer=0
        printf '%s\t%s\n' -1 8192 >size
        if test "$inpath" = piece.c; then
            "$here/bin/fragments" >piece.c 2>size &
            child=$!
        fi
        status=0
        "$cc" -c "$inpath" -o sample.o || status=$?
        if test "$inpath" = piece.c; then wait "$child" || writer=$?; fi
        test "$writer" -le 1
        test "$status" = 0
        nm --defined-only sample.o >symbols
        counts=$(awk '$3=="first"{a++} $3=="last"{b++} END{printf "%d\t%d",a,b}' symbols)
        printf '%s\t%s\t%d\t%s\t%d\t%s\n' "$(basename "$cc")" "$inpath" "$writer" "$(cat size)" "$status" "$counts" >>"$here/tests/latest-fragments.tsv"
    done
done
cat "$here/tests/latest-fragments.tsv"
)
