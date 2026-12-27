#!/bin/bash
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# From the disposable build directory. Never time the instrumented copies.
set -euo pipefail
arm=$1
src=src/count-$arm
mkdir -p "$src"
cp -r "src/$arm/." "$src/"
file=$src/src/buster/compiler/c_wavefront_lower.c
sed -i '
/^#define BUSTER_WF_MEMB_SATURATED /a #include "count.h"
/^    const WfMemberCache\* const c = eng->member_l1 +/a\    queries += 1u;
/^        result = wf_member_lookup_l2[_a-z]*(eng, fkey/i\        misses += 1u;
/^            const WfMemberSet\* const set = \(eng->members + idx;\|wf_member_probe(eng, idx);\)/i\            reads += 1u;
/^        const uint32_t slot = eng->member_order\[idx\];/a\        translated_reads += 1u;\n        empty_reads += slot == 0u;
/^            uint16_t slot = eng->member_order\[idx\];/a\            translated_writes += 1u;
/^        WfMemberSet\* const set = eng->members + \(physical\|idx\);/i\        writes += 1u;
' "$file"
test "$(grep -c 'queries += 1u;' "$file")" = 2
test "$(grep -c '^        misses += 1u;' "$file")" = 2
test "$(grep -c '^            reads += 1u;' "$file")" = 2
test "$(grep -c '^        writes += 1u;' "$file")" = 1
ccfile=$src/tools/wavefront/wf_cc.c
sed -i '440,$ {
/^                eng.tile_target = tile_target;/i\                record_memory(\&eng, init_flags, true);
            /^                    if (preamble_stats)/i\                    record_memory(\&eng, init_flags, false);
}
' "$ccfile"
test "$(grep -c 'record_memory' "$ccfile")" = 2
mapfile -d '' -t zen <zen5
read -r -a flags < <(sed -n 's/^buster-wf-cc compile //p' "$ROOT/tools/wavefront/drivers.flags")
read -r -a link < <(sed -n 's/^buster-wf-cc link //p' "$ROOT/tools/wavefront/drivers.flags")
mapping=0
if [[ $arm = ?f ]]; then mapping=1; fi
clang "${zen[@]}" "${flags[@]}" -DBUSTER_COUNT_DIRECTORY=$mapping -I"$src/src" -I"$ROOT/src" -I"$ROOT/tools/wavefront" -I"$REC" "$ccfile" -o "bin/count-$arm" "${link[@]}"
sha256sum "bin/count-$arm"
