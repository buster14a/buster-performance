#!/bin/bash
# Builds bald's two revisions as the record of 2026-12-06 did, one after another
for w in bald-old bald; do cd /home/user/kevinheavey/$w || exit 1; s=$(date +%s); nice scripts/build-release.sh -p bald --bin bald --no-default-features > /home/user/buster/build/5842-$w.log 2>&1; e=$?; echo "$w $(git log -1 --format=%h) build exit $e in $(( $(date +%s) - s )) s"; done
