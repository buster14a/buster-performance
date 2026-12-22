#!/usr/bin/env bash
# Container side: sync_best.sh NAME: the scratch tree `best` as it stands into the benchpress tree NAME.
set -euo pipefail
cd /tmp/claude-0/s/544133633855/scratchpad/best
tar czf - src tools/wavefront | timeout 120 tailscale ssh david@benchpress "cd ~/buster-fast-bench/4961-ceiling-claude && rm -rf $1 && mkdir $1 && tar xzf - -C $1 && sha256sum $1/src/buster/compiler/c_wavefront_intern.c | cut -c1-12"
sha256sum src/buster/compiler/c_wavefront_intern.c | cut -c1-12
