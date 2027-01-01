#!/usr/bin/env bash
# Starts the agent sessions of RUNBOOK.md with `claude -p`, one at a time, each in its own worktree of buster at today's main.
#   ./agent.sh check                 tools, clones and ways to the machines; spends nothing
#   ./agent.sh ping                  a session of a few cents: does the key work, and can it run a command?
#   ./agent.sh design                designs the whole compiler at max effort, with the source at hand
#   ./agent.sh second                the second experiment of design/: operators that the new lowering can't handle
#   ./agent.sh replay                the experiment of replay/
#   ./agent.sh experiment 07         tries to refute design 07 on the 9700X
#   ./agent.sh build 07              builds design 07
#   ./agent.sh resume NAME "TEXT"    goes on with the last session of design, second, replay, experiment-07 or build-07
#   ./agent.sh spent                 what the sessions cost so far
# From the environment: PLAN=1 uses your plan's sign-in instead of the API key; BUDGET (dollars), EFFORT, PERMISSION (auto);
# HELPERS="deepseek neon astra" allows those of the three; EXP (~/wf-exp) holds the sessions' folders; RUN (~/wf-batch) the batch's answers.
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
perf=$(git -C "$here" rev-parse --show-toplevel)
dev=$(dirname "$perf")
buster=${BUSTER:-$dev/buster}; memory=${MEMORY:-$dev/llm-memory}
EXP=${EXP:-$HOME/wf-exp}; RUN=${RUN:-$HOME/wf-batch}
MODEL=claude-opus-5-6
die() { echo "agent.sh: $*" >&2; exit 1; }

key() {
    if [ "${PLAN:-}" = 1 ]; then unset ANTHROPIC_API_KEY
    elif [ -z "${ANTHROPIC_API_KEY:-}" ] && [ -t 0 ]; then
        echo "Paste the API key of the organization with the credits, then press Enter. Nothing will show." >&2
        read -rs ANTHROPIC_API_KEY; export ANTHROPIC_API_KEY
    fi
    [ "${PLAN:-}" = 1 ] || [ -n "${ANTHROPIC_API_KEY:-}" ] || die "set ANTHROPIC_API_KEY to a key of the organization with the credits, or PLAN=1 to use your plan"
}
session() { # NAME EFFORT DOLLARS PROMPT-FILE [claude options]: one session in NAME's worktree
    local dir=$EXP/$1 answer
    exec 9> "$EXP/lock"; flock -n 9 || die "another session of this script is running, and they share the 9700X"
    answer=$dir/answer-$(date -u +%Y%m%dT%H%M%S).json
    echo "running in $dir, at most \$$3. What it does is in $dir/notes.md and its answer in $answer" >&2
    (cd "$dir/buster" && claude -p --model "$MODEL" --effort "${EFFORT:-$2}" --max-budget-usd "${BUDGET:-$3}" --permission-mode "${PERMISSION:-auto}" \
        --output-format json --name "$1" --add-dir "$dir" "$perf" "$memory" "${@:5}" < "$4" > "$answer") || true
    jq -e . "$answer" >/dev/null 2>&1 || die "no answer. See $answer"
    jq -r '.session_id' "$answer" > "$dir/session"
    [ "${PLAN:-}" = 1 ] || jq -r --arg n "$1" '"\(.total_cost_usd // 0)\t\($n)\t\(.subtype // "")"' "$answer" >> "$EXP/spent.tsv"
    jq -r '"\n\(.result // "stopped without a last word: \(.subtype)")\n\ncost: $\((.total_cost_usd // 0) * 100 | round / 100)\(if .is_error then "  (ended with an error or at its budget)" else "" end)"' "$answer"
}
folder() { # NAME: its folder and a fresh worktree
    local dir=$EXP/$1
    mkdir -p "$dir"
    if [ ! -e "$dir/buster" ]; then
        git -C "$buster" fetch -q origin main
        git -C "$buster" worktree add -q --detach "$dir/buster" origin/main
    fi
}
prompt() { # NAME PROMPT DOLLARS: the paths, the prompt, and the helpers that are allowed
    local dir=$EXP/$1 h
    cat <<EOF
Your folder is $dir: the design and its reviews are there, if there are any. Keep notes.md there: what you found, what runs, what is
next. Write it at least every 20 minutes, since this session stops without warning when it has cost \$${BUDGET:-$3}, and another one goes on from it.
You start in $dir/buster, a worktree of buster at today's main. The record with the scripts is $here. Clones: $perf, $memory.
Nobody can answer questions while you work. Where you would ask, take the cautious way and say so at the end.

EOF
    cat "$here/prompts/$2.md"
    for h in ${HELPERS:-}; do
        [ -f "$here/prompts/helper-$h.md" ] || die "no helper $h"
        [ "$h" != "$(set -- ${HELPERS:-}; echo "$1")" ] || { echo; cat "$here/prompts/helpers.md"; }
        cat "$here/prompts/helper-$h.md"
    done
}
number() { [[ ${1:-} =~ ^[0-9][0-9]$ ]] || die "which design? Two digits, such as 07"; }
start() { # NAME PROMPT EFFORT DOLLARS
    prompt "$1" "$2" "$4" > "$EXP/$1/prompt.md"
    session "$1" "$3" "$4" "$EXP/$1/prompt.md"
}

mkdir -p "$EXP"
command=${1:-}; shift || true
case $command in
check)
    bad=0; say() { printf '%-9s %s\n' "$1" "$2"; [ "$1" != MISSING ] || bad=1; }
    for t in claude git jq curl clang python3 flock; do if command -v $t >/dev/null; then say ok $t; else say MISSING $t; fi; done
    for r in "$buster" "$perf" "$memory"; do
        if git -C "$r" rev-parse --git-dir >/dev/null 2>&1; then say ok "$r"; else say MISSING "the clone $r"; fi; done
    if [ -n "${ANTHROPIC_API_KEY:-}" ]; then say ok "an API key is set"; else say note "no ANTHROPIC_API_KEY: only PLAN=1 works"; fi
    if timeout 30 tailscale ssh david@benchpress true 2>/dev/null; then say ok "the 9700X answers"; else say MISSING "a way to the 9700X: tailscale ssh david@benchpress"; fi
    if timeout 20 deepseek doctor >/dev/null 2>&1; then say ok "DeepSeek workers"; else say note "no DeepSeek workers from here"; fi
    if command -v t3 >/dev/null; then say ok "t3, for Neon"; else say note "no t3: leave neon out of HELPERS"; fi
    if command -v codex >/dev/null; then say ok "codex, for Astra"; else say note "no codex: leave astra out of HELPERS"; fi
    exit $bad
    ;;
ping)
    key; folder ping
    echo 'Run "git log -1 --oneline" with your shell tool and answer with its output alone.' > "$EXP/ping/prompt.md"
    session ping low 0.50 "$EXP/ping/prompt.md"
    ;;
design)
    key; folder design; [ -s "$EXP/design/pack.md" ] || "$here/pack.sh" "$buster" "$memory" > "$EXP/design/pack.md"
    cp "$RUN"/out/whole-*.md "$RUN"/out/design-*.md "$EXP/design/" 2>/dev/null || true
    start design max-design max 60
    ;;
second) key; folder second; cp "$here"/design/*.md "$EXP/second/"; start second second xhigh 30 ;;
replay) key; folder replay; cp "$here/replay/design.md" "$EXP/replay/"; start replay replay high 10 ;;
experiment)
    number "${1:-}"; key; [ -s "$RUN/out/design-$1.md" ] || die "no $RUN/out/design-$1.md"
    folder "experiment-$1"; cp "$RUN/out/design-$1.md" "$EXP/experiment-$1/design.md"
    cp "$RUN"/out/refute-"$1"-*.md "$EXP/experiment-$1/" 2>/dev/null || echo "agent.sh: design $1 has no reviews" >&2
    start "experiment-$1" experiment xhigh 15
    ;;
build)
    number "${1:-}"; key; from=$EXP/experiment-$1; [ -s "$from/notes.md" ] || die "design $1 has had no experiment"
    folder "build-$1"; cp "$from"/*.md "$EXP/build-$1/"; mv "$EXP/build-$1/notes.md" "$EXP/build-$1/experiment-notes.md"; rm -f "$EXP/build-$1/prompt.md"
    start "build-$1" build xhigh 80
    ;;
resume)
    [ -s "$EXP/${1:-}/session" ] || die "no session ${1:-} in $EXP"; [ -n "${2:-}" ] || die "what should it do?"; key
    printf '%s\n' "$2" > "$EXP/$1/prompt-again.md"
    session "$1" xhigh 15 "$EXP/$1/prompt-again.md" --resume "$(cat "$EXP/$1/session")"
    ;;
spent) if [ -s "$EXP/spent.tsv" ]; then cat "$EXP/spent.tsv"; awk '{ s += $1 } END { printf "%.2f dollars in all\n", s }' "$EXP/spent.tsv"; else echo "nothing yet"; fi ;;
*) sed -n '2,15p' "$0"; exit 2 ;;
esac
