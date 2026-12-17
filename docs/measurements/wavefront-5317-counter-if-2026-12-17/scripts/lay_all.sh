#!/usr/bin/env bash
set -u
DIR=~/buster-fast-bench/5331-claude
cd "$DIR"
true
scripts/lock.sh scripts/build_one.sh lay > res/build_lay.log 2>&1
sed -i 's/for arm in base new; do/for arm in ${ARMS:-base new}; do/' scripts/ucount.sh
ARMS="base lay new" scripts/lock.sh timeout -k 5 300 scripts/ucount.sh musl > res/ucount3_musl.log 2>&1
echo done > res/lay.status
