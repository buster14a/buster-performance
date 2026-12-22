#!/usr/bin/env bash
# benchpress side: pct.sh "PCTS": trees that differ from main only in the T1 growth threshold, both drivers each, built at once.
D="$HOME/buster-fast-bench/4961-ceiling-claude"; cd "$D"; . scripts/corp.sh
for p in $1; do rm -rf "pct$p"; cp -a --reflink=auto main "pct$p"; sed -i "s/^#define BUSTER_WF_T1_GROW_PCT 75u/#define BUSTER_WF_T1_GROW_PCT ${p}u/" "pct$p/src/buster/compiler/c_wavefront_base.h"; grep -c "GROW_PCT ${p}u" "pct$p/src/buster/compiler/c_wavefront_base.h"; done
for p in $1; do scripts/build.sh "$D/pct$p" "$D/bin-pct$p" >/dev/null 2>&1 & done; wait; ls -d bin-pct*
