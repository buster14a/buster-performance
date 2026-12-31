#!/usr/bin/env bash
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Run after check-layers.sh. Use the sources it generated, and check their hashes first.
set -euo pipefail
export LC_ALL=C
if [[ $# != 3 ]]; then
    echo "usage: bash run-layers.sh REPLAY_DIRECTORY LAYERS_DIRECTORY NEW_DIRECTORY" >&2
    exit 2
fi
w=$(realpath -e -- "$1")
proof=$(realpath -e -- "$2")
n=$(cd "$(dirname "$0")" && pwd -P)
(cd "$proof" && sha256sum --quiet -c "$n/checks/layer-hashes.sha256")
mkdir -- "$3"
cd -- "$3"
out=$PWD
mapfile -d '' -t host < "$w/host.args"
(
    cd "$w/single"
    clang "${host[@]}" -O3 -fno-strict-aliasing -fsigned-char -ffp-contract=off \
        -Wall -Wextra -Werror -Isrc -fno-pie -S src/buster/app/opt.c -o "$out/single.s"
    clang -fno-pie "$out/single.s" -o "$out/single-opt" -static \
        -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start
)
for g in through6 seven eight; do
    mkdir "$g"
    cp "$proof/$g/cases.c" "$g/"
done
clang -std=c17 -Wall -Wextra -Werror -O2 "$n/layers-call.c" -o make-caller
for g in through6 seven eight;do (
 cd "$g"
 case "$g" in through6) range='0 6';; seven) range='7 7';; eight) range='8 8';;esac
 awk '/^int f[0-9]/{sub(/ \{ .*$/, ";")}{print}' cases.c > cases.h
 ../make-caller $range > run.c
 for cc in gcc clang;do
   "$cc" -std=gnu17 -O0 -Werror -c run.c -o "$cc-run.o" >"$cc.log" 2>&1 || { head -11 "$cc.log";exit 1; }
   "$cc" -std=gnu17 -O1 -Werror -c cases.c -o "$cc.o" >"$cc-test.log" 2>&1 || { head -9 "$cc-test.log";exit 2; }
   "$cc" "$cc-run.o" "$cc.o" -o "$cc-test"
   echo "$g $cc";./"$cc-test"
 done
);done
printf 'group\tarm\tlevel\ttile\tsha256\tgcc\tclang\n' > execution.tsv
for g in through6 seven eight;do
(
  cd "$g"
  case "$g" in through6) expected=650240;; seven) expected=655360;; eight) expected=1310720;; esac
  for cc in gcc clang;do test "$(./"$cc-test")" = "PASS $expected calls";done
  for level in 2 1 3;do
   for tile in 0 64;do
    for arm in merge single layered early;do
     opts=()
     case "$arm" in
      merge) bin="$w/parent/buster-opt";;
      single) bin="$out/single-opt";;
      layered) bin="$w/resolved/buster-opt";;
      early) bin="$w/resolved/buster-opt";opts=(--opt-eager-decls);;
     esac
     key="$arm-$level-$tile"
     "$bin" -w -O"$level" --opt-strict --opt-verify --tile-target "$tile" "${opts[@]}" -c cases.c -o "$key.o" > "$key.log" 2>&1||{ echo "$g $key";tail -7 "$key.log";exit 2; }
     if [[ $arm == early ]];then cmp "$key.o" "layered-$level-$tile.o";fi
     if [[ $tile == 64 ]];then cmp "$key.o" "$arm-$level-0.o";fi
     for cc in gcc clang;do
       "$cc" "$cc-run.o" "$key.o" -o "$cc-$key"
       "./$cc-$key" > "$cc-$key.log" || { echo "failed $g $cc $key";exit 1; }
       grep -Fxq "PASS $expected calls" "$cc-$key.log"
     done
     printf '%s\t%s\t%u\t%u\t%s\t%d\t%d\n' "$g" "$arm" "$level" "$tile" "$(sha256sum "$key.o" | cut -c1-64)" "$expected" "$expected" >>../execution.tsv
    done
    echo "PASS $g O$level $tile"
   done
  done
)
done
test "$(wc -l <execution.tsv)" = 73
cmp execution.tsv "$n/checks/layer-execution.tsv"
awk 'NR>1{count+=$6+$7;a[$1,$3,$5]++;seen[$1,$3]++}END{print count,length(a),length(seen)}' execution.tsv
