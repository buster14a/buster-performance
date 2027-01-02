#!/bin/bash
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# On the build machine, after all four image digests match.
set -euo pipefail
export LC_ALL=C
r=$(realpath "$(dirname "$0")")
cd "$1"
sha256sum --quiet -c "$r/four.sha256"
objdump --version | sed -n 1p
for pad in 0 1056; do
    for arm in t6p t6s; do
        f=$arm/p$pad/buster-cc
        echo "== $f"
        nm -nS --defined-only "$f" | awk '$4=="wf_plan_tile_tokens.tokens" || $4=="wf_baked_macros_raw"'
        for symbol in wf_engine_init_ex wf_materialize_baked_pp_cold memcpy wf_cc_start wf_cc_main wf_cli_take wf_cli_in_list; do
            objdump -d -Mintel --no-show-raw-insn --disassemble="$symbol" "$f" |
            awk -v sym="$symbol" '
                $2=="<" sym ">:" {print; next}
                sym=="wf_engine_init_ex" && /DWORD PTR \[rdi\*4\+0x4(32720|2ef60)\]/ {print}
                sym=="wf_materialize_baked_pp_cold" && /esi,0x4(35898|320d8)/ {n=4}
                n>0 {print; n--}
                sym=="memcpy" && /zmm1,ZMMWORD PTR \[rsi\]$/ && !shown++ {print}
                sym=="wf_cc_start" && /call.*wf_cc_start_c/ {print}
                sym=="wf_cc_main" && /\[rsp/ && ++shown<=3 {print}
                (sym=="wf_cli_take" || sym=="wf_cli_in_list") && /push +r15/ && !shown++ {print}
            '
        done
    done
done
