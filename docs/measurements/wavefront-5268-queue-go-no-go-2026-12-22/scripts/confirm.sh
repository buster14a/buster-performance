#!/bin/bash
# confirm CORPUS ROUNDS HOLD: the fixed arms, wall only then counted, fresh copies of both binaries each hold
set -u
cd "$(dirname "$0")"; . ./common.sh
C=$1; R=$2; H=$3; W=$T/confirm.$C.$H; rm -rf -- "$W"; mkdir -p "$W" out; ARMS=(); NAMES=()
[ -x bin/qrun3 ] || "$CLANG" -O2 -Wall -Wextra -Werror qrun3.c -o bin/qrun3 || exit 1
cat bin/cc-base > "$W/main"; cat bin/cc-probe4 > "$W/probe"; chmod +x "$W/main" "$W/probe"; sha256sum "$W/main" "$W/probe"; P="$W/probe"
one $C main1 "$W/main"; one $C main1c2 "$W/main"; sed -i 's/^@cmd=0/@cmd=2/' "$W/main1c2.arm"; one $C probe1 "$P"
split $C split8 "$W/main"
one $C arm3 "$P" --jobs-probe 8 0 4 32 1
one $C arm4 "$P" --jobs-probe 8 2 4 32 1
one $C r64 "$P" --jobs-probe 8 0 8 64 1
one $C r128 "$P" --jobs-probe 8 0 8 128 1
host
QRUN_NOCTR=1 taskset -c 15 bin/qrun3 "$R" "out/confirm.$C.wall.$H.tsv" "${ARMS[@]}"; s=$?; echo "qrun wall exit $s"; [ $s = 0 ] || exit 1
taskset -c 15 bin/qrun3 "$R" "out/confirm.$C.ctr.$H.tsv" "${ARMS[@]}"; s=$?; echo "qrun counted exit $s"; [ $s = 0 ] || exit 1
check; s=$?; echo "check exit $s"
for a in arm3 arm4 r64; do for k in 1 2 3 4 5; do (cd "$W/$a.d"; mapfile -t v < "$W/$a.args"; taskset -c 0-7 "${v[0]}" --jobs-report "${v[@]:1}" 2>&1 | sed "s/^/$a /"); done; done
host; rm -rf -- "$W"; [ $s = 0 ] && echo "confirm done"
