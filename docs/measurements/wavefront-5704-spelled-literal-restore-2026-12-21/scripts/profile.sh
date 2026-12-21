#!/usr/bin/env bash
# profile.sh CORPUS RUNS EVENT PERIOD: perf record of EVENT (user) over RUNS cold compiles of the stock driver on CPU 2,
# samples by function. One lock hold.
set -euo pipefail
DIR=~/buster-fast-bench/5704-claude
OUT=/dev/shm/5704-claude; mkdir -p "$OUT" "$DIR/res"
source "$DIR/corp.sh"; args_for "$1"
printf '%s\0' "${ARGS[@]}" > "$OUT/args"
cat > "$OUT/loop.sh" <<LOOP
#!/usr/bin/env bash
mapfile -d '' -t A < "$OUT/args"
for r in \$(seq 1 "$2"); do env -i setarch -R taskset -c 2 "$DIR/cc-stock" "\${A[@]}" || echo "run failed"; done
LOOP
chmod +x "$OUT/loop.sh"
R="$DIR/res/$1.profile.$3.txt"
cat /proc/loadavg > "$R"
perf record -q -e "$3:u" -c "$4" -o "$OUT/p.data" -- "$OUT/loop.sh" 2>> "$R"
cat /proc/loadavg >> "$R"
perf report -i "$OUT/p.data" --comm cc-stock --sort symbol --stdio 2>> "$R" | grep -v "^$" | head -60 >> "$R"
perf report -i "$OUT/p.data" --comm cc-stock --sort symbol --stdio 2>/dev/null | grep -E "spell|restore_spelled" >> "$R" || true
grep -E "Event count|spell|restore_spelled|Samples" "$R"
rm -rf "$OUT"
