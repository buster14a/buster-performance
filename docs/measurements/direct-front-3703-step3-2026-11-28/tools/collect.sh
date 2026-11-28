#!/bin/bash
# collect.sh: the record's scripts, tools and results from the scratch directory and the 9700X, with the scratch
# directory's path as /scratch and the lock's lines that name other sessions removed.
set -euo pipefail
S=/scratch
R=/home/user/buster-performance/docs/measurements/direct-front-3703-step3-2026-11-28
put() { sed "s|$S|/scratch|g" "$1" > "$2"; }
rm -f "$R"/scripts/final2.sh "$R"/scripts/final3.sh
for f in annot.sh batch.sh direct_main.c features.txt final.sh last2.sh last3.sh par.sh par9.sh tinyprof.sh fullprof.sh tiny.sh lock.sh mk.sh prof.sh push-tree.sh small.sh stage.sh mk-local.sh run-local.sh small-local.sh; do put "$S/bp/$f" "$R/scripts/$f"; done
for f in dbg.sh dir.sh musl.sh one.sh sq.sh tall.sh tdir.sh tdone.sh verify-objects.sh final-checks.sh fuzz-final.sh smoke.sh recheck.sh; do put "$S/t/$f" "$R/tools/$f"; done
for f in tokdump.c mk-tokdump.sh scan_check.c scanmarks.c gen_scan_cases.py; do put "$S/dev/$f" "$R/tools/$f"; done
for f in front_wrap.c frontfuzz.c clangcmp.sh reduce.py; do put "$S/fuzz/$f" "$R/tools/$f"; done
put "$S/fuzz/mk.sh" "$R/tools/mk-frontfuzz.sh"
chmod +x "$R"/scripts/*.sh "$R"/tools/*.sh
mkdir -p "$R/results" "$S/fetch"
timeout 300 tailscale ssh david@benchpress 'cd ~/buster-fast-bench/3703-claude-front/results && tar czf - --exclude="*.perf" .' > "$S/fetch/results.tgz"
rm -rf "$S/fetch/results" && mkdir -p "$S/fetch/results" && tar xzf "$S/fetch/results.tgz" -C "$S/fetch/results"
for f in "$S"/fetch/results/*; do
  [ -f "$f" ] || continue
  n=$(basename "$f")
  case "$n" in *.done) continue;; esac
  # The lock's waiting lines name its holder, whose command may be several lines: from such a line, the lines up to
  # this run's own first one (lock.sh's "load before:", or the other busy processes' report) are left out.
  awk '/^exclusive\.sh: waiting for the 9700X, held by:/ { skip = 1; next } skip && (/^load before:/ || /^exclusive\.sh: other processes busy/) { skip = 0 } !skip { print }' "$f" > "$R/results/$n"
done
ls "$R/results" | wc -l
grep -l "codex\|claude-[a-z]*-[a-z0-9]*" "$R"/results/* 2>/dev/null | head -5 || true
