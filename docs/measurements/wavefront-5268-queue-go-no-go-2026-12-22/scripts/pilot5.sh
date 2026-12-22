#!/bin/bash
# pilot5: the fixed probe (probe4): pick the prefix and the page policy
set -u
cd "$(dirname "$0")"; . ./common.sh
C=$1; R=$2; W=$T/pilot5.$C; rm -rf -- "$W"; mkdir -p "$W" out; ARMS=(); NAMES=()
cp bin/cc-base "$W/main"; cp bin/cc-probe4 "$W/probe"; sha256sum "$W/main" "$W/probe"
P="$W/probe"
one $C main1 "$W/main"; split $C split8 "$W/main"
one $C q0 "$P" --jobs-probe 8 0 4 32 1; one $C q0hp "$P" --jobs-probe 8 0 4 32 2
one $C p2 "$P" --jobs-probe 8 2 4 32 1; one $C p4 "$P" --jobs-probe 8 4 4 32 1; one $C p8 "$P" --jobs-probe 8 8 4 32 1
one $C p16 "$P" --jobs-probe 8 16 4 32 1; one $C p32 "$P" --jobs-probe 8 32 4 32 1; one $C p8hp "$P" --jobs-probe 8 8 4 32 2
one $C fix "$P" --jobs-probe 8 0 167 167 1; one $C r64 "$P" --jobs-probe 8 0 8 64 1; one $C r16 "$P" --jobs-probe 8 0 2 16 1
host; taskset -c 15 bin/qrun2 "$R" "out/pilot5.$C.tsv" "${ARMS[@]}"; s=$?; echo "qrun exit $s"; [ $s = 0 ] || exit 1
check; echo "check exit $?"
for a in q0 p8; do for k in 1 2 3; do (cd "$W/$a.d"; mapfile -t v < "$W/$a.args"; taskset -c 0-7 "${v[0]}" --jobs-report "${v[@]:1}" 2>&1 | sed "s/^/$a /"); done; done
host; rm -rf -- "$W"; echo done
