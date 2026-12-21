#!/bin/bash
set -u
cd $HOME/buster-fast-bench/5730-opencode || exit 1
scripts/hold.sh build-head scripts/build-head.sh
scripts/gate.sh
