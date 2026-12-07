#!/usr/bin/env bash
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Freezes buster#2042's native experiment from the off-host preparation and the 9700X's baked identities, before any
# calibration trial. Writes frozen/{plans/*.json,experiment.json,experiment.sha256,identities.tsv,schedule.tsv}.
#   freeze.sh RECORD AA_TRIALS SLOWDOWN_TRIALS
set -euo pipefail
export LC_ALL=C TZ=UTC
record=$1 aa=$2 slowdowns=$3
frozen="$record/frozen"
hash() { sha256sum | cut -d' ' -f1; }
field() { awk -F '\t' -v a="$1" -v b="$2" '$1 == a && $2 == b {print $3}' "$frozen/$3"; }
mkdir -p "$frozen/plans"
plan()
{
    local id=$1 rounds=$2 prefix=$3
    shift 3
    jq -n --arg case "canary-2042-$id" --argjson rounds "$rounds" --argjson copies "$copies" --argjson warmups "$warmups" --args '
        {version:1,case:$case,unit:"relative-layout",layouts:$ARGS.positional,sessions:1,rounds:$rounds,
         rounds_per_block:1,copies:$copies,warmups:$warmups,
         metrics:[{name:"wall_ms",role:"primary",budget_ppm:10000},{name:"user_ms",role:"diagnostic",budget_ppm:10000}]}' \
        "${@/#/$prefix}" > "$frozen/plans/$id.json"
}
placements=(0 16 32 48 2048 2064 2080 2096)
orders=(o0 o1 o2 o3 o4 o5 o6 o7)
copies=$(sed -n 's/^    copies=\([0-9]*\)$/\1/p' "$frozen/suite.sh")
warmups=$(sed -n 's/^    warmups=\([0-9]*\)$/\1/p' "$frozen/suite.sh")
rounds_sqlite=$(sed -n 's/.*sqlite-object) rounds=\([0-9]*\);.*/\1/p' "$frozen/suite.sh")
rounds_unit=$(sed -n 's/.*lua-unit-object) rounds=\([0-9]*\);.*/\1/p' "$frozen/suite.sh")
rounds_lua=$(sed -n 's/.*lua-arithmetic) rounds=\([0-9]*\);.*/\1/p' "$frozen/suite.sh")
plan sqlite-object "$rounds_sqlite" checker- "${placements[@]}"
plan lua-unit-object "$rounds_unit" checker- "${placements[@]}"
plan lua-arithmetic "$rounds_lua" link- "${orders[@]}"
# Baked compiler identities (host-preparation/baked.tsv: side, placement, unbaked, baked) and Lua executables.
binaries()
{
    local sentinel=$1 side=$2
    if [[ "$sentinel" == lua-arithmetic ]]; then
        for o in "${orders[@]}"; do sha256sum < "$record/bundle/$side/lua/lua-$o" | cut -d' ' -f1; done
    else
        for p in "${placements[@]}"; do awk -F '\t' -v s="$side" -v p="$p" '$1 == s && $2 == p {print $4}' "$record/host-preparation/baked.tsv"; done
    fi | jq -R . | jq -s -c .
}
host=$(cat "$frozen/host-identity")
toolchain=$(hash < "$record/preparation/records/toolchain.txt")
harness=$( { sha256sum "$record/scripts/trial.sh" "$record/scripts/campaign.sh" "$frozen/suite.sh" | cut -d' ' -f1
             awk -F '\t' '$1 == "base" && $2 == 0 {print $4}' "$record/host-preparation/baked.tsv"
             cat "$frozen/profile_order.h.sha256"; } | hash)
corpus_id=391e729af6587355050881752558e790299cfe638c7dc7803bd028a8535ebcbd
lua_archive=4f18ddae154e793e46eeab727c59ef1c0c0c2b744e7b94219710d76f530629ae
arithmetic=$(hash < "$record/inputs/arithmetic.lua")
lua_unit=$(sed -n 's/^lua_unit=//p' "$frozen/suite.sh")
: > "$frozen/identities.tsv"
build=$(field base source sides.tsv)
sentinels='[]'
for id in sqlite-object lua-unit-object lua-arithmetic; do
    case "$id" in
        sqlite-object) category=compile_throughput corpus=$corpus_id ;;
        lua-unit-object) category=compile_latency corpus=$(printf '%s\n' "$corpus_id" "$lua_archive" "$lua_unit.c" | hash) ;;
        lua-arithmetic) category=generated_runtime corpus=$(printf '%s\n' "$corpus_id" "$lua_archive" "$arithmetic" | hash) ;;
    esac
    recipe=$( { printf '%s\n' "$id" BUSTER_HOST_ARCH=znver5 BUSTER_DEBUG_INFO=0 BUSTER_LINKER=lld BUSTER_BAKE=0-then-9700x
               hash < "$frozen/plans/$id.json"
               sed -n "/^sqlite_flags=/,/^lua_unit=/p;/^measure_env=/p;/^sentinel_setup/,/^}/p;/^sentinel_directory/,/^}/p;/^sentinel_arguments/,/^}/p" "$frozen/suite.sh"
               cat "$record/preparation/records/lua-orders.tsv"; } | hash)
    for f in host toolchain corpus harness recipe; do printf '%s\t%s\t%s\n' "$id" "$f" "${!f}" >> "$frozen/identities.tsv"; done
    sentinels=$(jq -c --arg id "$id" --arg category "$category" --arg plan "frozen/plans/$id.json" \
        --arg plan_sha "$(hash < "$frozen/plans/$id.json")" \
        --arg host "$host" --arg toolchain "$toolchain" --arg corpus "$corpus" --arg harness "$harness" --arg recipe "$recipe" \
        --argjson base "$(binaries "$id" base)" --argjson candidate "$(binaries "$id" candidate)" --argjson slow "$(binaries "$id" slowdown)" \
        --arg s_source "$(field slowdown source sides.tsv)" --arg s_tree "$(field slowdown tree sides.tsv)" --arg s_bundle "$(field slowdown bundle_sha256 sides.tsv)" '
        . + [{id:$id,category:$category,paired_plan:$plan,paired_plan_sha256:$plan_sha,
              identity:{host:$host,toolchain:$toolchain,corpus:$corpus,harness:$harness,recipe:$recipe},
              base_binaries:$base,candidate_binaries:$candidate,slowdown_binaries:$slow,
              slowdown:{source:$s_source,tree:$s_tree,bundle_sha256:$s_bundle},slowdown_ppm:30000}]' <<< "$sentinels")
done
jq -n --argjson aa "$aa" --argjson slowdowns "$slowdowns" --argjson sentinels "$sentinels" \
    --arg b_source "$(field base source sides.tsv)" --arg b_tree "$(field base tree sides.tsv)" --arg b_bundle "$(field base bundle_sha256 sides.tsv)" \
    --arg c_source "$(field candidate source sides.tsv)" --arg c_tree "$(field candidate tree sides.tsv)" --arg c_bundle "$(field candidate bundle_sha256 sides.tsv)" '
    {version:1,policy:"disabled",evidence_kind:"native",measurement_budget_ms:90000,lease_budget_ms:150000,
     aa_trials:$aa,slowdown_trials:$slowdowns,max_false_alarm_ppm:50000,min_detection_ppm:900000,
     base:{source:$b_source,tree:$b_tree,bundle_sha256:$b_bundle},
     candidate:{source:$c_source,tree:$c_tree,bundle_sha256:$c_bundle},
     sentinels:$sentinels}' > "$frozen/experiment.json"
hash < "$frozen/experiment.json" > "$frozen/experiment.sha256"
# The fixed slot order: every slot once, shuffled by a seeded generator (Python's random, seed 2042).
python3 -I -c '
import random, sys
aa, slow = int(sys.argv[1]), int(sys.argv[2])
slots = [("aa", t, "-") for t in range(1, aa + 1)]
for target in ("sqlite-object", "lua-unit-object", "lua-arithmetic"):
    slots += [("slowdown", t, target) for t in range(1, slow + 1)]
slots.append(("candidate", 1, "-"))
random.Random(2042).shuffle(slots)
print("order\tkind\ttrial\ttarget")
for i, (k, t, g) in enumerate(slots, 1):
    print(f"{i}\t{k}\t{t}\t{g}")
' "$aa" "$slowdowns" > "$frozen/schedule.tsv"
