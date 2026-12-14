#!/bin/bash
set -e
D=$HOME/buster-fast-bench/4273-antigravity
export EXCLUSIVE_OWNER=antigravity-4273
export EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/4273
mkdir -p $D/results
log=$D/results/wave4-tests.log
: > "$log"
cd $D/wave4

echo "=== check-call-graph ===" | tee -a "$log"
EXCLUSIVE_TITLE="Wave4 check-call-graph" ~/buster-fast-bench/exclusive.sh timeout -k 10 300 ./build.sh check-call-graph --config Release >> "$log" 2>&1
echo "EXIT=$? (check-call-graph)" | tee -a "$log"
sleep 1

echo "=== -fsyntax-only -Wall -Werror ===" | tee -a "$log"
EXCLUSIVE_TITLE="Wave4 self-check" ~/buster-fast-bench/exclusive.sh timeout -k 10 300 ./build/compiler -fsyntax-only -march=native -Isrc -fwrapv -funsigned-char -fno-strict-aliasing -Wall -Werror src/buster/compiler/main.c >> "$log" 2>&1
echo "EXIT=$? (self-check)" | tee -a "$log"
sleep 1

echo "=== buster_ld.c -fsyntax-only -Wall -Werror ===" | tee -a "$log"
EXCLUSIVE_TITLE="Wave4 buster_ld self-check" ~/buster-fast-bench/exclusive.sh timeout -k 10 300 ./build/compiler -fsyntax-only -march=native -Isrc -fwrapv -funsigned-char -fno-strict-aliasing -Wall -Werror src/buster/compiler/buster_ld.c >> "$log" 2>&1
echo "EXIT=$? (buster_ld self-check)" | tee -a "$log"
sleep 1

for t in \
  "test-link" \
  "test-import --cross-check" \
  "test-lanes" \
  "test-object-writer --cross-check" \
  "test-executable" \
  "test-dynamic --cross-check" \
  "test-static --cross-check" \
  "test-foreign --cross-check" \
  "test-foreign-corpus"
do
  echo "=== $t ===" | tee -a "$log"
  EXCLUSIVE_TITLE="Wave4 $t" ~/buster-fast-bench/exclusive.sh timeout -k 15 600 ./build/compiler $t >> "$log" 2>&1
  rc=$?
  echo "EXIT=$rc ($t)" | tee -a "$log"
  [ $rc -eq 0 ] || exit $rc
  sleep 1
done

echo "=== verify-identity-wave4 ===" | tee -a "$log"
EXCLUSIVE_TITLE="Wave4 identity 40/40" ~/buster-fast-bench/exclusive.sh timeout -k 15 300 $D/scripts/verify-identity-wave4.sh | tee $D/results/wave4-identity.log
echo WAVE4_TESTS_DONE
