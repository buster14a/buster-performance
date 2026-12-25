#!/bin/bash
# Four holds of 90 s of the three ways of sampling, one lock each.
cd "$HOME/buster-fast-bench/claude-6269-sampling-2026-12-25" || exit 1
export EXCLUSIVE_OWNER=claude-6269 EXCLUSIVE_TITLE="How wf_bench --linker samples (#6269)" EXCLUSIVE_LINK=https://github.com/buster14a/buster/pull/6322
B="$HOME/buster-fast-bench/claude-5885-linker-d243f0d1b117408e" I="$HOME/buster-fast-bench/linker-inputs/f5cf1c344517031c"
sha256sum sampling "$B"/{base,head}/p?/buster-ld "$I"/hello_pie.line > used.sha256
for hold in 1 2 3 4; do
    "$HOME/buster-fast-bench/exclusive.sh" ./sampling "$B" "$I" 90 $hold > hold-$hold.part 2>> run.log && mv hold-$hold.part hold-$hold.txt
    echo "hold $hold: $? $(date -u +%FT%TZ) $(wc -l < hold-$hold.txt)" >> run.log
    sleep 20
done
echo finished >> run.log
