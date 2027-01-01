#!/usr/bin/env bash
# Builds the context pack that every request of batch.sh starts with. Usage: ./pack.sh [BUSTER [LLM_MEMORY]] > pack.md
# Everything comes from fixed commits, so the same pack is made on every machine and the API's prompt cache can hit.
# The pack holds notes of the private llm-memory repository: don't commit it here.
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
perf=$(git -C "$here" rev-parse --show-toplevel)
buster=${1:-$perf/../buster}
memory=${2:-$perf/../llm-memory}
buster_at=0552739f6031631d2e74edf5fc4a97e222fe7930
perf_at=aa5ca94d29f913437b831b584d5921f3fa5180f9
memory_at=9024f342be28c952aa14699f0bd6f07ff65166bd

need() { # REPO COMMIT
    git -C "$1" cat-file -e "$2^{commit}" 2>/dev/null || git -C "$1" fetch -q --depth 1 origin "$2" ||
        { echo "pack.sh: $1 does not have $2" >&2; exit 1; }
}
need "$buster" "$buster_at"; need "$perf" "$perf_at"; need "$memory" "$memory_at"

doc() { # TITLE TEXT-COMMAND...
    local title=$1; shift
    printf '\n<document title="%s">\n' "$title"
    "$@"
    printf '</document>\n'
}
record() { git -C "$perf" show "$perf_at:docs/measurements/$1"; }
record_head() { record "$1" | sed -n "1,$2p"; }
record_users() { record "$1" | grep -E '^(#|user|U )' | sed -n '1,60p'; }
note() { git -C "$memory" show "$memory_at:projects/buster-fast/$1.md" | awk 'n >= 2; /^---$/ { n++ }'; }

o0_only() { # Keeps of the walks' text, which three walks share, what -O0 compiles
    awk '
        function value(expression,    part, n, i, v) {
            sub(/^ *#(if|elif) */, "", expression)
            n = split(expression, part, / *\|\| */)
            for (i = 1; i <= n; i++) {
                v = part[i] ~ /WALK_MOPS/
                if (part[i] ~ /^!/) v = !v
                if (v) return 1
            }
            return 0
        }
        /^ *#(if|ifdef|ifndef) / {
            ours[++d] = /^ *#if !?BUSTER_WF_(WALK_|ENABLE_TRACE)/; up[d] = off
            if (ours[d]) { took[d] = value($0); off = up[d] || !took[d]; next }
        }
        /^ *#elif / && ours[d] { v = !took[d] && value($0); took[d] = took[d] || v; off = up[d] || !v; next }
        /^ *#else/ && ours[d] { off = up[d] || took[d]; took[d] = 1; next }
        /^ *#endif/ { mine = ours[d]; off = up[d]; d--; if (mine) next }
        !off { print }'
}
functions() { # FILE NAME...: each whole definition, from its first line to the "}" in the first column
    local file=$1 name text; shift
    text=$(git -C "$buster" show "$buster_at:src/buster/compiler/$file")
    case $file in lower_walk_*) text=$(o0_only <<<"$text") ;; esac
    for name in "$@"; do
        printf '\n// %s: %s\n' "$file" "$name"
        awk -v name="$name" '
            !on && /^[a-zA-Z_]/ && !/;[ \t]*$/ && !/^#/ && match($0, "(^|[^a-zA-Z0-9_])" name "\\(") { on = 1; n = 0; open = 0 }
            on { keep[n++] = $0 }
            on && /^\{/ { open = 1 }
            on && !open && /;[ \t]*$/ { on = 0 }
            on && open && /^\}/ { for (i = 0; i < n; i++) print keep[i]; found = 1; exit }
            END { if (!found) { print "pack.sh: no definition of " name > "/dev/stderr"; exit 1 } }' <<<"$text"
    done
}
structures() { # FILE NAME...
    local file=$1 name text; shift
    text=$(git -C "$buster" show "$buster_at:src/buster/compiler/$file")
    for name in "$@"; do
        awk -v name="$name" '$0 == "struct " name { on = 1 } on { print } on && /^\};/ { found = 1; exit } END { exit !found }' <<<"$text" ||
            { echo "pack.sh: no struct $name" >&2; exit 1; }
    done
}

cat "$here/prompts/pack-head.md"
after=wavefront-0c-after-6826-4961-2026-12-29
doc "Record of 30 December 2026: the newest state, what paid, what lost, where the time goes" record $after/README.md
doc "Its working notes: prices of an instruction and a misprediction, all timing holds, all rejected designs" record $after/notes/status.md
doc "Its profile: what the 9700X says" record $after/profile-9700x/README.md
doc "sqlite3.c, share of all cycles by function" record_users $after/profile-9700x/final-branch/sqlite3.txt
doc "raddbg_main.c, share of all cycles by function" record_users $after/profile-9700x/final-branch/raddbg.txt
doc "sqlite3.c, mispredicted branches by source line (modelled)" record_head $after/profile-9700x/mispredictions-model-sqlite3.txt 70
doc "Stalls by function, head of the file" record_head $after/profile-9700x/stalls-by-function.txt 45
doc "Record of 21 December: seven designs built or bounded, none won" record wavefront-4961-ceiling-2026-12-21/README.md
doc "Record of 22 December: mispredictions in function bodies" record wavefront-4961-body-mispredicts-2026-12-22/README.md
doc "Record of 22 December: a lowerer that takes several tokens a jump, exact and slower" record wavefront-5822-multi-token-lowerer-2026-12-22/README.md
doc "Record of 21 December: the replay bound of function bodies" record wavefront-4961-replay-bound-2026-12-21/README.md
doc "Record of 27 December: the small flat lowerer without recursion, three forms, all slower" record wavefront-6504-hot-cold-l1i-diet-2026-12-27/README.md
doc "Record of 26 December: pass boundaries" record wavefront-pass-boundaries-5697-test-2026-12-26/README.md
doc "Record of 26 December: work, limits and counters of eight corpora" record wavefront-4961-strict-10x-2026-12-26/LIMITS.md
for n in wavefront-5483-5484-zen5-silicon-laws-2026-12-18 wavefront-5489-5490-5491-0c-floor-laws-2026-12-18 \
    dispatch-entropy-bounds-mispredict-rewrites fewer-mispredictions-behind-a-longer-chain-lose \
    branch-free-code-must-fit-the-reorder-window-zen5 vector-loop-mispredict-wait-is-not-recoverable \
    misprediction-has-no-one-price-sweep-placements a-modelled-l1i-miss-is-worth-next-to-nothing \
    branch-history-seeding-refuted-zen5 ceiling-before-building-a-lever; do
    doc "Note: $n" note "$n"
done
doc "Source: the tile, the expression's result" structures engine.h WfTile WfType
doc "Source: the lexer's core" functions lex.c wf_lex_tile_core wf_warp_inactive_if_impl
doc "Source: the interner's hot path" functions intern.c wf_intern_t1s_batch wf_intern_block_scan
doc "Source: the macro plans' hot path" functions pp.c wf_pp_expand_raw_to_tile wf_pp_exec_mac_soa
doc "Source: the depths of parentheses and braces" functions lower.c wf_scan_depths wf_structure_core
doc "Source: phrases of declarations" functions lower_decl_phrase.c wf_fs_phrase_run wf_fs_define
doc "Source: the walk over an expression, as -O0 compiles it" functions lower_walk_expr.c wf_eval_expr
doc "Source: the walk over a body's statements, as -O0 compiles it" functions lower_walk_body.c wf_lower_function_body_impl
doc "Source: binary operators, calls and functions" functions lower.c wf_apply_binary_hot wf_eval_direct_call_hot wf_lower_function
doc "Source: the 16-wide encoder" functions encode.c wf_encode_flush
printf '\n</pack>\n'
