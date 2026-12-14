#!/bin/bash
# Sets up ~/buster-fast-bench/3449-claude-fable: a clone at main and its Release build under the lock.
set -uo pipefail
D=~/buster-fast-bench/3449-claude-fable
mkdir -p "$D" && cd "$D"
export EXCLUSIVE_OWNER=claude-3449-fable EXCLUSIVE_TITLE="Compiler backend issues: #3449 IR verifier" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3449
if [ ! -d base ]; then git clone -q https://github.com/buster14a/buster base || { echo "clone failed" > setup.status; exit 1; }; fi
git -C base fetch -q origin main && git -C base checkout -q --detach 403b0684 || { echo "checkout failed" > setup.status; exit 1; }
git -C base rev-parse HEAD > base.commit
(cd base && ~/buster-fast-bench/exclusive.sh timeout -k 5 1500 ./build.sh --config Release > "$D/build-base.log" 2>&1) || { echo "build failed" > setup.status; exit 1; }
cp base/build/compiler compiler-base
sha256sum compiler-base > compiler-base.sha256
echo ok > setup.status
