#!/usr/bin/env bash
set -euo pipefail
export LC_ALL=C
name=${1:-sweep}
case "$name" in
    sweep) flag=-O2 ;;
    control) flag=-O0 ;;
    *) exit 2 ;;
esac
if [ ! -f "$name/manifest" ]; then
    bash scripts/hold.sh "$name-build" 225 sweep-build "$name"
fi
cd "$name"
owner=codex-6521-final-6b2f7b76
printf '%s\n' "$owner" "Wavefront #6521 B2 column converter ($flag sweep)" https://github.com/buster14a/buster/pull/6521 >owner
link="$HOME/buster-fast-bench/$owner-sweep-$(sha256sum < manifest | cut -c1-16)"
if [ ! -e "$link" ]; then ln -sT "$PWD" "$link"; fi
test "$(readlink "$link")" = "$PWD"
unset BUSTER_SWEEP_LOCK BUSTER_SWEEP_PAUSE
# The controller takes the normal admission lock. It runs argv[0] under exclusive.sh for each hold.
exec -a ../scripts/in-hold.sh ./wf_bench --sweep run . >>run.log 2>&1
