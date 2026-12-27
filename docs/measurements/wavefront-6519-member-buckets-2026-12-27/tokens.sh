#!/bin/bash
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Match the consumed-token denominator in #4961 lab/work.h and patches/probe.diff.
set -euo pipefail
mkdir -p src/tokens
cp -r src/od/. src/tokens/
file=src/tokens/src/buster/compiler/c_wavefront.c
sed -i '1i static unsigned long lowered_tokens;
    /const uint32_t consumed = wf_lower_tile(eng, true_eof \&\& !has_defer);/a\        lowered_tokens += consumed;
' "$file"
test "$(grep -c 'lowered_tokens +=' "$file")" = 1
ccfile=src/tokens/tools/wavefront/wf_cc.c
sed -i '440,$ {
    /^                    if (preamble_stats)/i\                    char text[32];\n                    unsigned n = wf_str_u32(text, (uint32_t)lowered_tokens);\n                    text[n++] = 10;\n                    if (wf_sys_call3(SYS_write, 2, (long)text, n) != n)\n                    {\n                        wf_sys_exit(91);\n                    }
}
' "$ccfile"
test "$(grep -c 'lowered_tokens' "$ccfile")" = 1
mapfile -d '' -t zen <zen5
read -r -a flags < <(sed -n 's/^buster-wf-cc compile //p' "$ROOT/tools/wavefront/drivers.flags")
read -r -a link < <(sed -n 's/^buster-wf-cc link //p' "$ROOT/tools/wavefront/drivers.flags")
clang "${zen[@]}" "${flags[@]}" -Isrc/tokens/src -I"$ROOT/src" -I"$ROOT/tools/wavefront" "$ccfile" -o bin/tokens "${link[@]}"
sha256sum bin/tokens
