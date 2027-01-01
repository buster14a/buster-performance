#!/usr/bin/env bash
# Sends the design round and the refutation round through the Message Batches API and keeps the books.
#   ./batch.sh count               tokens of one request (free)
#   ./batch.sh whole 1-3 [send]    designs of the whole compiler: writes the requests and prints their worst cost; "send" also submits them
#   ./batch.sh designs 1-4 [send]  the same for designs of one change
#   ./batch.sh refute 3,17 [send]  the same for three reviews of each of these designs
#   ./batch.sh brief 3 arithmetic  writes one of these reviews as a prompt for another model instead
#   ./batch.sh status | fetch | table | spent
# Settings, from the environment: RUN (~/wf-batch), LIMIT_USD (35), MAX_TOKENS (128000), EFFORT (max for designs, xhigh for
# reviews), and the key: ANTHROPIC_API_KEY, or the sign-in of "ant auth login".
# RUN holds the pack, which has private notes: keep it out of public repositories.
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
RUN=${RUN:-$HOME/wf-batch}
LIMIT_USD=${LIMIT_USD:-35}
MAX_TOKENS=${MAX_TOKENS:-128000}
API=${API:-https://api.anthropic.com}
MODEL=claude-opus-5-6
# Dollars a million tokens in a batch, half the standard prices: input, one-hour cache write, cache read, output.
PRICE='{"in": 2, "write": 4, "read": 0.10, "out": 10}'
mkdir -p "$RUN"/{requests,out,batches}

die() { echo "batch.sh: $*" >&2; exit 1; }
for t in jq curl awk; do command -v $t >/dev/null || die "needs $t"; done

headers() { # The key goes to curl through a descriptor, so that no process list shows it
    printf 'anthropic-version: 2026-10-21\ncontent-type: application/json\n'
    if [ -n "${ANTHROPIC_API_KEY:-}" ]; then
        printf 'x-api-key: %s\n' "$ANTHROPIC_API_KEY"
    elif command -v ant >/dev/null; then
        local token; token=$(ant auth print-credentials --access-token) || return 1
        printf 'authorization: Bearer %s\n' "$token"
    fi
}
call() { # METHOD PATH [BODY-FILE]: prints the answer, or ends with the API's message
    local reply code h
    h=$(headers) || die "ant has no credentials"
    [[ $h == *x-api-key* || $h == *authorization* ]] || die "set ANTHROPIC_API_KEY, or sign in with: ant auth login"
    reply=$(mktemp "$RUN/reply.XXXXXX")
    code=$(curl -sS -o "$reply" -w '%{http_code}' -X "$1" -H @<(printf '%s\n' "$h") ${3:+--data-binary @"$3"} "$API$2") || { rm -f "$reply"; die "no answer from $API$2"; }
    if [ "$code" != 200 ]; then
        echo "batch.sh: HTTP $code: $(jq -r '.error.message // .' "$reply" 2>/dev/null || head -c 500 "$reply")" >&2
        rm -f "$reply"; exit 1
    fi
    cat "$reply"; rm -f "$reply"
}
pack() {
    [ -s "$RUN/pack.md" ] || { "$here/pack.sh" > "$RUN/pack.part" && mv "$RUN/pack.part" "$RUN/pack.md"; }
}
pack_tokens() { # Counted by the API once it was asked; before that a guess on the high side
    if [ -s "$RUN/tokens" ]; then cat "$RUN/tokens"; else echo $(($(wc -c < "$RUN/pack.md") * 2 / 5)); fi
}
request() { # ID EFFORT PROMPT-FILE
    jq -nc --arg id "$1" --arg effort "$2" --arg model "$MODEL" --argjson max "$MAX_TOKENS" --rawfile pack "$RUN/pack.md" --rawfile prompt "$3" '
        {custom_id: $id, params: {model: $model, max_tokens: $max, thinking: {type: "adaptive"}, output_config: {effort: $effort},
            system: [{type: "text", text: $pack, cache_control: {type: "ephemeral", ttl: "1h"}}],
            messages: [{role: "user", content: $prompt}]}}'
}
fill() { # TEMPLATE NAME FILE [NAME FILE]: the files' text is put in as it is, in one pass
    jq -nj --rawfile t "$1" --arg a "$2" --rawfile av "$3" --arg b "${4:-}" --rawfile bv "${5:-/dev/null}" '
        ($t | split("{{" + $a + "}}")) as $p
        | if ($p | length) != 2 then error("no place for " + $a) else . end
        | $p | map(if $b == "" then . else split("{{" + $b + "}}") | join($bv) end) | join($av)'
}
numbers() { # 1-4,9 -> 01 02 03 04 09
    local part from to n
    [[ ${1:-} =~ ^[0-9]+(-[0-9]+)?(,[0-9]+(-[0-9]+)?)*$ ]] || die "which ones? For example 1-4 or 3,17"
    for part in ${1//,/ }; do
        from=$((10#${part%-*})); to=$((10#${part#*-}))
        for ((n = from; n <= to; n++)); do printf '%02d\n' "$n"; done
    done | sort -u
}
spent() { # Fetched batches at their real cost, the others at their worst
    find "$RUN/batches" -name '*.cost' -exec cat {} + | awk '{ s += $1 } END { printf "%.2f\n", s }'
}
submit() { # NAME COUNT FILE WORD
    local worst total id reply
    worst=$(jq -n --argjson p "$PRICE" --argjson n "$2" --argjson t "$(pack_tokens)" --argjson m "$MAX_TOKENS" --argjson bytes "$(cat "$RUN"/prompt.bytes)" \
        '($n * ($t * $p.write + $m * $p.out) + $bytes / 2 * $p.in) / 1e6 * 100 | ceil / 100')
    total=$(awk -v a="$worst" -v b="$(spent)" 'BEGIN { printf "%.2f", a + b }')
    echo "$2 requests in $3. At worst \$$worst; with what was sent before \$$total of \$$LIMIT_USD."
    if [ "$4" != send ]; then echo 'Not sent. Add "send" to submit them.'; return; fi
    awk -v a="$total" -v b="$LIMIT_USD" 'BEGIN { exit !(a <= b) }' ||
        die "over the limit. Send fewer, fetch what is finished so that its real cost counts, lower MAX_TOKENS or raise LIMIT_USD"
    reply=$(call POST /v1/messages/batches "$3") ||
        die "not sent, or sent without an answer. Look at the Console's list of batches before you send it again"
    id=$(jq -er .id <<<"$reply") || die "no batch in the answer: $reply"
    echo "$worst worst $1" > "$RUN/batches/$id.cost"
    echo "sent: $id"
}
collect() { # FILE: joins the requests to one batch
    jq -c '{requests: .}' -s "$RUN"/requests/new/*.json > "$1"
}
start() { pack; rm -rf "$RUN/requests/new"; mkdir -p "$RUN/requests/new"; : > "$RUN/prompts.txt"; }

command=${1:-}; shift || true
case $command in
count)
    start
    head -1 "$here/prompts/angles.tsv" | cut -f2 > "$RUN/angle"
    fill "$here/prompts/design.md" ANGLE "$RUN/angle" > "$RUN/prompt"
    request count max "$RUN/prompt" | jq -c '.params | {model, system, messages}' > "$RUN/count.json"
    tokens=$(call POST /v1/messages/count_tokens "$RUN/count.json" | jq -er .input_tokens)
    echo "$tokens" > "$RUN/tokens"; echo "$tokens tokens of input a request"
    ;;
whole | designs)
    if [ "$command" = whole ]; then kind=whole; angles=whole.tsv; else kind=design; angles=angles.tsv; fi
    which=$(numbers "${1:-}"); start; n=0
    for i in $which; do
        awk -F '\t' -v i="$i" '$1 == i { print $2 }' "$here/prompts/$angles" > "$RUN/angle"
        [ -s "$RUN/angle" ] || die "no starting point $i"
        ! [ -e "$RUN/out/$kind-$i.md" ] || die "$kind-$i is there already. Move it away to ask again"
        fill "$here/prompts/$kind.md" ANGLE "$RUN/angle" > "$RUN/prompt"; cat "$RUN/prompt" >> "$RUN/prompts.txt"
        request "$kind-$i" "${EFFORT:-max}" "$RUN/prompt" > "$RUN/requests/new/$kind-$i.json"; n=$((n + 1))
    done
    wc -c < "$RUN/prompts.txt" > "$RUN/prompt.bytes"
    collect "$RUN/requests/$command-$1.json"; submit "$command-$1" "$n" "$RUN/requests/$command-$1.json" "${2:-}"
    ;;
refute)
    which=$(numbers "${1:-}"); start; n=0
    for i in $which; do
        [ -s "$RUN/out/design-$i.md" ] || die "no design $i. Fetch it first"
        while IFS=$'\t' read -r lens text; do
            if [ -e "$RUN/out/refute-$i-$lens.md" ]; then echo "refute-$i-$lens is there already: left out"; continue; fi
            printf '%s' "$text" > "$RUN/lens"
            fill "$here/prompts/refute.md" DESIGN "$RUN/out/design-$i.md" LENS "$RUN/lens" > "$RUN/prompt"; cat "$RUN/prompt" >> "$RUN/prompts.txt"
            request "refute-$i-$lens" "${EFFORT:-xhigh}" "$RUN/prompt" > "$RUN/requests/new/refute-$i-$lens.json"; n=$((n + 1))
        done < "$here/prompts/lenses.tsv"
    done
    [ "$n" -gt 0 ] || die "nothing left to ask"
    wc -c < "$RUN/prompts.txt" > "$RUN/prompt.bytes"
    collect "$RUN/requests/refute-$1.json"; submit "refute-$1" "$n" "$RUN/requests/refute-$1.json" "${2:-}"
    ;;
brief) # The same review as a file for another model, which reads pack.md beside it
    i=$(numbers "${1:-}"); lens=${2:-arithmetic}
    [[ $i =~ ^[0-9]+$ ]] && [ -s "$RUN/out/design-$i.md" ] || die "one fetched design, such as: brief 07 arithmetic"
    awk -F '\t' -v l="$lens" '$1 == l { printf "%s", $2 }' "$here/prompts/lenses.tsv" > "$RUN/lens"; [ -s "$RUN/lens" ] || die "no lens $lens"
    pack
    { echo "The pack is the file $RUN/pack.md. Read it first."; echo
      fill "$here/prompts/refute.md" DESIGN "$RUN/out/design-$i.md" LENS "$RUN/lens"; } > "$RUN/brief-$i-$lens.md"
    echo "$RUN/brief-$i-$lens.md: save the answer as $RUN/out/refute-$i-$lens.md"
    ;;
status | fetch)
    shopt -s nullglob
    for cost in "$RUN"/batches/*.cost; do
        id=$(basename "$cost" .cost); read -r _ state name < "$cost"
        [ "$state" = worst ] || continue
        batch=$(call GET "/v1/messages/batches/$id")
        echo "$name $id: $(jq -r '"\(.processing_status), \(.request_counts | to_entries | map("\(.key) \(.value)") | join(", "))"' <<<"$batch")"
        [ "$command" = fetch ] && [ "$(jq -r .processing_status <<<"$batch")" = ended ] || continue
        call GET "/v1/messages/batches/$id/results" > "$RUN/batches/$id.jsonl"
        while IFS= read -r line; do
            one=$(jq -r '.custom_id | select(test("^[a-zA-Z0-9_-]{1,64}$"))' <<<"$line")
            [ -n "$one" ] || die "a result without a name in $RUN/batches/$id.jsonl"
            type=$(jq -r .result.type <<<"$line"); stop=$(jq -r '.result.message.stop_reason // ""' <<<"$line")
            text=$(jq -r '[.result.message.content[]? | select(.type == "text") | .text] | join("")' <<<"$line")
            if [ "$type" = succeeded ] && [ "$stop" = end_turn ] && [ -n "$text" ]; then
                printf '%s\n' "$text" > "$RUN/out/$one.md"
            else
                [ -z "$text" ] || printf '%s\n' "$text" > "$RUN/out/$one.partial"
                echo "  $one: no whole answer ($type $stop $(jq -c '.result.error // empty' <<<"$line"))"
            fi
        done < "$RUN/batches/$id.jsonl"
        real=$(jq -s --argjson p "$PRICE" '[.[] | .result.message.usage // empty
            | .input_tokens * $p.in + (.cache_creation_input_tokens // 0) * $p.write + (.cache_read_input_tokens // 0) * $p.read + .output_tokens * $p.out]
            | (add // 0) / 1e6 * 10000 | ceil / 10000' "$RUN/batches/$id.jsonl")
        echo "$real fetched $name" > "$cost"
        jq -rs '[.[] | .result.message.usage // empty] | "  output tokens: \(map(.output_tokens) | "\(add // 0) in all, \(max // 0) at most"); cache: \(map(.cache_read_input_tokens // 0) | add // 0) read, \(map(.cache_creation_input_tokens // 0) | add // 0) written"' "$RUN/batches/$id.jsonl"
        echo "  cost \$$real"
    done
    echo "counted so far: \$$(spent) of \$$LIMIT_USD"
    ;;
table)
    shopt -s nullglob
    for f in "$RUN"/out/*.md; do
        result=$(grep '^RESULT: ' "$f" | tail -1 | sed 's/^RESULT: //' || true)
        jq -r --arg f "$(basename "$f" .md)" '[$f, .sqlite3_mcycles, .raddbg_mcycles, (.confidence // .verdict), (.title // .reason)] | @tsv' <<<"$result" 2>/dev/null | grep . ||
            printf '%s\t?\t?\t?\tno RESULT line: read the file\n' "$(basename "$f" .md)"
    done | sort -t $'\t' -k1,1
    ;;
spent) spent ;;
*) sed -n '2,11p' "$0"; exit 2 ;;
esac
