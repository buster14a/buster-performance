#!/bin/bash
set -e
D=$HOME/buster-fast-bench/4273-antigravity
export EXCLUSIVE_OWNER=antigravity-4273
export EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/4273
mkdir -p $D/tmp $D/results/wave5-sanitize
cd $D/wave5

line=$(grep -P "^buster_ld\t" $D/lists/wave5/synth_g.mt.list)
IFS=$'\t' read -r -a f <<< "$line"
ld_args=("${f[@]:4}")

for sanitizer in address thread; do
  EXCLUSIVE_TITLE="Wave5 $sanitizer compiler build" BUSTER_SANITIZER=$sanitizer ~/buster-fast-bench/exclusive.sh timeout -k 15 1500 ./build.sh --config Release > $D/results/wave5-sanitize/$sanitizer.compiler.build.log 2>&1
  echo "build exit $?" >> $D/results/wave5-sanitize/$sanitizer.compiler.build.log
  sleep 1

  EXCLUSIVE_TITLE="Wave5 $sanitizer buster-ld build" BUSTER_SANITIZER=$sanitizer ~/buster-fast-bench/exclusive.sh timeout -k 15 600 ./build.sh --config Release --target buster-ld > $D/results/wave5-sanitize/$sanitizer.buster_ld.build.log 2>&1
  echo "build exit $?" >> $D/results/wave5-sanitize/$sanitizer.buster_ld.build.log
  sleep 1

  n=0
  for t in "test-link" "test-executable" "test-foreign --cross-check"; do
    n=$((n + 1))
    EXCLUSIVE_TITLE="Wave5 $sanitizer $t" TMPDIR=$D/tmp ~/buster-fast-bench/exclusive.sh timeout -k 15 1500 ./build/compiler $t > $D/results/wave5-sanitize/$sanitizer.test$n.log 2>&1
    rc=$?
    echo "test exit $rc ($t)" >> $D/results/wave5-sanitize/$sanitizer.test$n.log
    [ $rc -eq 0 ] || exit $rc
    sleep 1
  done

  ld_bin=$D/wave5/build/cmake/native-${sanitizer}-O3/Release/buster-ld
  EXCLUSIVE_TITLE="Wave5 $sanitizer synth_g.mt buster-ld" TMPDIR=$D/tmp ~/buster-fast-bench/exclusive.sh timeout -k 15 600 bash -c 'mkdir -p /dev/shm/4273-antigravity/synth_g && (cd "$1" && "$2" "${@:3}") && sha256sum /dev/shm/4273-antigravity/synth_g/buster_ld.out && rm -rf /dev/shm/4273-antigravity/synth_g' _ "${f[2]}" "$ld_bin" "${ld_args[@]}" > $D/results/wave5-sanitize/$sanitizer.synth_g_mt.buster_ld.log 2>&1
  rc=$?
  echo "test exit $rc (synth_g.mt buster-ld)" >> $D/results/wave5-sanitize/$sanitizer.synth_g_mt.buster_ld.log
  [ $rc -eq 0 ] || exit $rc
  grep -q "^226610e1268c6d2352058ac4b2787388f48f7e2ffff4d276b5d0ae46dfa140e4 " $D/results/wave5-sanitize/$sanitizer.synth_g_mt.buster_ld.log
  sleep 1
done
rm -rf $D/tmp/buster-*
echo WAVE5_SANITIZE_DONE
