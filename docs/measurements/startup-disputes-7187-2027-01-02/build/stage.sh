#!/bin/bash
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# From an empty directory, assemble the original lists with a new equal-length prefix.
set -euo pipefail
export LC_ALL=C SOURCE_DATE_EPOCH=1700000000
q=$(realpath "$(dirname "$0")"/../../relink-qualification-7187-2027-01-01)
images=$(realpath "$1")
probe=$(realpath "$2")
prefix=$3
test "${#prefix}" = 53
mkdir tools build bins
cp "$probe"/tools/{fault-child,places} tools/
cp "$q"/{focus.tsv,selection.mk,direct.tsv,conditional.tsv,probes.sha256,sources.sha256} .
cp "$q"/build/{layout,private}.sha256 build/
grep -hE '  t6[sp]/p(0|1056)/buster-cc$' build/{layout,private}.sha256 >four.sha256
test "$(wc -l <four.sha256)" = 4
(cd "$images" && sha256sum --quiet -c "$OLDPWD/four.sha256")
cut -c67- four.sha256 | (cd "$images" && tar cf - -T -) | tar -C bins -xf -
cut -c67- sources.sha256 | (cd "$probe" && tar cf - -T -) | tar -xf -
make -sf selection.mk lists prefix="$prefix"
sha256sum --quiet -c sources.sha256 -c probes.sha256
(cd bins && sha256sum -c ../four.sha256)
(cd lists && sha256sum --quiet -c ../lists.sha256)
wc -l lists/f0-{0,1056}
sed -n 4p lists/f0-0 | grep '/00068.c$'
sed -n 21p lists/f0-1056 | grep '/00181.c$'
