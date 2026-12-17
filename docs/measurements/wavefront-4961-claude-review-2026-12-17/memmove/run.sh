#!/bin/sh
# Usage: sh run.sh BUSTER_CHECKOUT SQLITE3_DIR UNITY_DIR
# Builds the static driver at main 972214c8 with mm.patch (memmove, which memcpy aliases, counts calls and bytes by
# return address and prints them to stderr at exit), compiles six inputs and attributes the bytes with addr2line.
set -eu
B=$1; SQ=$2; U=$3
rm -rf tree out; mkdir -p tree/src/buster tree/tools out
git -C "$B" archive 972214c823a577a34f2f395fe4cd633c82a9c16e src/buster/compiler tools/wavefront | tar -xf - -C tree
(cd tree && patch -p1 < ../mm.patch)
(cd tree && clang -O3 -g -march=znver5 -fno-strict-aliasing -Wall -Wextra -static -Wl,--wrap=__register_frame_info \
    -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start -Isrc tools/wavefront/wf_cc.c -o ../buster-wf-cc-mm)
./buster-wf-cc-mm -c "$SQ/sqlite3.c" -o out/sq.o 2> out/sq.mm
./buster-wf-cc-mm -c "$U/u.c" -o out/u.o -I"$U" 2> out/u.mm
for f in tests/ci/campaign.c tests/arena/resources.c tools/dco/dco.c tools/ci/single_return.c; do
    ./buster-wf-cc-mm -c "$B/$f" -o out/$(basename $f .c).o -I"$B/src" 2> out/$(basename $f .c).mm
done
python3 -I summarize.py buster-wf-cc-mm out/sq.mm out/u.mm out/campaign.mm out/resources.mm out/dco.mm out/single_return.mm
