#!/usr/bin/env bash
# The max design session on your API credits, from nothing: checks this computer, asks for the key, tries it for a few cents, and starts the session
# once you agree. The key is kept for this run alone, in memory.
set -euo pipefail
cd "$(dirname "$0")"
missing=()
for t in git jq curl python3 flock claude; do command -v "$t" >/dev/null || missing+=("$t"); done
if [ ${#missing[@]} -gt 0 ]; then
    echo "Please install first: ${missing[*]}"
    [[ " ${missing[*]} " != *" claude "* ]] || echo "For claude: curl -fsSL https://claude.ai/install.sh | bash"
    exit 1
fi
dev=$(cd ../../../.. && pwd)
for r in buster llm-memory; do [ -d "$dev/$r/.git" ] || { echo "The clone $dev/$r is missing."; exit 1; }; done
if [ -z "${ANTHROPIC_API_KEY:-}" ]; then
    echo "Paste the API key of the Console organization that has your credits, then press Enter. Nothing will show."
    read -rs ANTHROPIC_API_KEY
    export ANTHROPIC_API_KEY
fi
[ -n "$ANTHROPIC_API_KEY" ] || { echo "No key was entered."; exit 1; }
echo; echo "1. Trying the key with a session of a few cents..."
./agent.sh ping
echo; echo "Look at the Console now: your included credits should have gone down a little, not a balance of your own."
dollars=${BUDGET:-60}
read -rp "2. Start the design at max effort? It stops when it has cost \$$dollars. Type yes: " answer
[ "$answer" = yes ] || { echo "Not started. Nothing more was spent."; exit 0; }
BUDGET=$dollars ./agent.sh design
echo; echo "The design is in $(pwd)/design, and on GitHub if the session pushed it."
