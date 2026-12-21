#!/usr/bin/env bash
# profile2.sh CORPUS RUNS ARM PERIOD: perf record of user cycles over RUNS cold compiles of the experiment's driver run as cc-ARM
# on CPU 2: samples by function, and the spelled-literal walk annotated. One lock hold.
set -uo pipefail
DIR=~/buster-fast-bench/5704-claude
OUT=/dev/shm/5704-claude; rm -rf "$OUT"; mkdir -p "$OUT/bin" "$DIR/res"
source "$DIR/corp.sh"; args_for "$1"
cp "$DIR/cc-exp" "$OUT/bin/cc-exp"; ln -s cc-exp "$OUT/bin/cc-$3"
printf '%s\0' "${ARGS[@]}" > "$OUT/args"
cat > "$OUT/loop.sh" <<LOOP
#!/usr/bin/env bash
mapfile -d '' -t A < "$OUT/args"
for r in \$(seq 1 "$2"); do env -i setarch -R taskset -c 2 "$OUT/bin/cc-$3" "\${A[@]}" || echo "run failed"; done
LOOP
chmod +x "$OUT/loop.sh"
R="$DIR/res/$1.$3.profile.txt"
cat /proc/loadavg > "$R"
perf record -q -e cycles:u -c "$4" -o "$OUT/p.data" -- "$OUT/loop.sh" 2>> "$R"
cat /proc/loadavg >> "$R"
perf report -i "$OUT/p.data" --comm "cc-$3" --sort symbol --stdio 2>> "$R" > "$OUT/rep.txt"
grep -v "^$" "$OUT/rep.txt" | head -45 >> "$R"
grep -E "spell|restore_spelled" "$OUT/rep.txt" >> "$R"
perf annotate -i "$OUT/p.data" --stdio -s wf_spell_decode_batch 2>/dev/null | grep -v "^\s*$" > "$DIR/res/$1.$3.annotate.txt"
grep -E "Event count|spell|restore_spelled" "$R"
rm -rf "$OUT"
