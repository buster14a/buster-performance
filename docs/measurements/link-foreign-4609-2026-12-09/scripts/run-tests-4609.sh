#!/bin/bash
set -euo pipefail
D=$HOME/buster-fast-bench/4609-antigravity
OUT=$D/results/tests
mkdir -p "$OUT"
export EXCLUSIVE_OWNER=antigravity-4609
export EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/4609

cd "$D/repo"

EXCLUSIVE_TITLE="4609 unit tests 1" ~/buster-fast-bench/exclusive.sh timeout -k 15 600 bash -c '
set -e
for t in \
  "test-lanes" \
  "test-link" \
  "test-object-writer --cross-check" \
  "test-import --cross-check" \
  "test-bind --cross-check" \
  "test-executable" \
  "test-inflate" \
  "test-dynamic --cross-check" \
  "test-static --cross-check"
do
  echo "=== $t ==="
  ./build/compiler $t
done
' > "$OUT/unit-suites-1.log" 2>&1
echo "UNIT_SUITES_1_OK"
sleep 1

EXCLUSIVE_TITLE="4609 foreign suites" ~/buster-fast-bench/exclusive.sh timeout -k 15 600 bash -c '
set -e
echo "=== test-foreign --cross-check ==="
./build/compiler test-foreign --cross-check
echo "=== test-foreign-corpus ==="
./build/compiler test-foreign-corpus
' > "$OUT/foreign-suites.log" 2>&1
echo "FOREIGN_SUITES_OK"
sleep 1

EXCLUSIVE_TITLE="4609 identity 40/40" ~/buster-fast-bench/exclusive.sh timeout -k 15 300 python3 "$D/scripts/verify-identity-4609.py" > "$OUT/identity-40.log" 2>&1
grep -q "ALL_IDENTICAL (40/40)" "$OUT/identity-40.log"
grep -q "FALLBACK_IDENTICAL" "$OUT/identity-40.log"
echo "IDENTITY_40_OK"
sleep 1

EXCLUSIVE_TITLE="4609 daemon verify" ~/buster-fast-bench/exclusive.sh timeout -k 15 300 "$D/scripts/verify-daemon-4609.sh" > "$OUT/daemon-verify.log" 2>&1
grep -q "DAEMON_VERIFY_ALL_PASS" "$OUT/daemon-verify.log"
echo "DAEMON_VERIFY_OK"
