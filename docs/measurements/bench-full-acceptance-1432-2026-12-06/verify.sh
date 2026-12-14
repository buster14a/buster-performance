#!/bin/bash
# Independent check of one /bench worker run's block artifacts.
# usage: verify.sh RUN_ID VERIFY_DIR REPO_ROOT
set -uo pipefail
run=$1 V=$2 R=$3
req=$V/request/request.tsv
kv() { awk -F '\t' -v key="$2" '$1 == key { print $2 }' "$1"; }
key=$(kv $req key); C=$(kv $req controller)
ctree=$(git -C "$R" rev-parse "$C^{tree}")
gh api "repos/buster14a/buster/actions/runs/$run/artifacts?per_page=100" > $V/artifacts.json
jq -r '.artifacts[] | "\(.id)\t\(.name)\t\(.size_in_bytes)\t\(.digest)\t\(.expired)"' $V/artifacts.json > $V/artifacts.tsv
echo "artifacts: $(wc -l < $V/artifacts.tsv)"
total_members=0; complete=0; bad=0; runtimes=""
for b in $(awk -F '\t' '{print $1}' $V/plan/blocks.tsv | sort -u); do
    name="bench-result-$key-$b-1"
    line=$(awk -F '\t' -v n="$name" '$2 == n' $V/artifacts.tsv)
    if [ -z "$line" ] || [ "$(printf '%s\n' "$line" | wc -l)" != 1 ]; then echo "$b: MISSING artifact"; bad=$((bad+1)); continue; fi
    id=$(cut -f1 <<< "$line"); dig=$(cut -f4 <<< "$line" | sed 's/^sha256://')
    d=$V/blocks/$b; rm -rf "$d"; mkdir -p "$d/x"
    gh api "repos/buster14a/buster/actions/artifacts/$id/zip" > "$d/a.zip"
    zsha=$(sha256sum < "$d/a.zip" | cut -d' ' -f1)
    [ "$zsha" = "$dig" ] && zok=ok || zok=MISMATCH
    python3 -I -c "import zipfile,sys; zipfile.ZipFile(sys.argv[1]).extractall(sys.argv[2])" "$d/a.zip" "$d/x"
    ( cd "$d/x" && sha256sum --quiet -c SHA256SUMS ) > "$d/sums.out" 2>&1 && sums=ok || sums=FAIL
    listed=$(awk '{print $2}' "$d/x/SHA256SUMS" | sort); actual=$(cd "$d/x" && find . -type f ! -name SHA256SUMS | sort)
    [ "$listed" = "$actual" ] && cover=ok || cover=MISMATCH
    members=$(wc -l < "$d/x/SHA256SUMS"); total_members=$((total_members+members))
    rec=$d/x/record.json
    idok=$(jq -r --arg key "$key" --arg b "$b" --argjson pr "$(kv $req pr)" --arg head "$(kv $req head)" --arg ht "$(kv $req head_tree)" \
        --arg base "$(kv $req base)" --arg bt "$(kv $req base_tree)" --arg c "$C" --arg ct "$ctree" --arg recipe "$(kv $req recipe)" \
        --arg corpus "$(kv $req corpus)" --arg sel "$(kv $req selection)" '
        if (.version == 1 and .key == $key and .pr == $pr and .group == $b and .head == $head and .head_tree == $ht and
            .base == $base and .base_tree == $bt and .controller == $c and .control_tree == $ct and .recipe == $recipe and
            .corpus == $corpus and .selection == $sel and .mode == "full") then "ok" else "MISMATCH" end' "$rec")
    status=$(jq -r '"\(.status) exit=\(.exit_status)"' "$rec")
    runtime=$(jq -r '.bundle_runtime_sha256 // ""' "$rec"); runtimes="$runtimes $runtime"
    awk -F '\t' -v b="$b" '$1 == b {print $2}' $V/plan/blocks.tsv | LC_ALL=C sort > "$d/expected"
    jq -r '.metrics[].group' "$rec" | LC_ALL=C sort > "$d/actual"
    cmp -s "$d/expected" "$d/actual" && groups="ok($(wc -l < "$d/expected"))" || groups="MISMATCH($(wc -l < "$d/actual")/$(wc -l < "$d/expected"))"
    nc=$(jq '[.metrics[] | select(.status == "complete")] | length' "$rec")
    replay=ok
    for g in $(jq -r '.metrics[] | select(.status == "complete") | .group' "$rec"); do
        t="$d/x/$g/timing.txt"
        [ -f "$t" ] || { replay="MISSING:$g"; break; }
        [ "$(sha256sum < "$t" | cut -d' ' -f1)" = "$(jq -r --arg g "$g" '.metrics[] | select(.group == $g) | .timing_sha256' "$rec")" ] || { replay="SHA:$g"; break; }
        [ "$(stat -c %s "$t")" = "$(jq -r --arg g "$g" '.metrics[] | select(.group == $g) | .timing_bytes' "$rec")" ] || { replay="BYTES:$g"; break; }
        $V/bench-run report --mode full --timing "$t" --rounds 1 > "$d/replay-$g.json" || { replay="READER:$g"; break; }
        p='{status,metric,unit,direction,verdict,values,delta_percent,control_delta_percent,limitations}'
        a=$(jq -S "$p" "$d/replay-$g.json"); c=$(jq -S --arg g "$g" ".metrics[] | select(.group == \$g) | $p" "$rec")
        [ "$a" = "$c" ] || { replay="VALUES:$g"; break; }
    done
    rcpt=$d/x/receipts.tsv
    rc=$(awk -F '\t' -v h="$(kv $req head)" -v ht="$(kv $req head_tree)" -v bs="$(kv $req base)" -v bt="$(kv $req base_tree)" -v c="$C" -v ct="$ctree" '
        ($1=="head"&&$2!=h)||($1=="head_tree"&&$2!=ht)||($1=="base"&&$2!=bs)||($1=="base_tree"&&$2!=bt)||($1=="controller"&&$2!=c)||($1=="control_tree"&&$2!=ct)||($1=="collector"&&$2!=bs) {bad++}
        $1=="exit_helper"&&$2!="0" {bad++} END {print (bad ? "MISMATCH" : "ok")}' "$rcpt" 2>/dev/null || echo none)
    hb=$(kv "$rcpt" head_binary); bb=$(kv "$rcpt" base_binary); hc=$(kv "$rcpt" head_config); bc=$(kv "$rcpt" base_config)
    echo "$b: zip=$zok sums=$sums cover=$cover members=$members identity=$idok status=[$status] groups=$groups complete_metrics=$nc replay=$replay receipts=$rc head_bin=${hb:0:12} base_bin=${bb:0:12} cfg=$([ "$hc" = "$bc" ] && echo same || echo differ) runtime=${runtime:0:12}"
    [ "$(jq -r .status "$rec")" = complete ] && complete=$((complete+1)) || bad=$((bad+1))
done
echo "complete_blocks=$complete bad=$bad total_members=$total_members distinct_runtimes=$(tr ' ' '\n' <<< "$runtimes" | grep -c . | xargs -I{} echo {}) unique=$(tr ' ' '\n' <<< "$runtimes" | grep . | sort -u | wc -l)"
