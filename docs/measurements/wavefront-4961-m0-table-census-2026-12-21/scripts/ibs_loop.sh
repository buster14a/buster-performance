#!/usr/bin/env bash
# ibs_loop.sh CORPUS RUNS PERIOD TAG: one perf session over RUNS cold compiles (address randomization off, CPU 2), IBS op
# sampling with data addresses. One lock hold. Writes res/CORPUS.TAG.samples.zst: the compiler's own load and store
# samples as "addr data_src_hex weight ip sym", and res/CORPUS.TAG.{map,log}: the first run's table map, counts.
set -euo pipefail
DIR=~/buster-fast-bench/m0-census-claude
OUT=/dev/shm/m0-census; mkdir -p "$OUT" "$DIR/res"
source "$DIR/corp.sh"; args_for "$1"
RUNS="$2"; PERIOD="$3"; TAG="$4"
cd "$DIR"
L="$DIR/res/$1.$TAG.log"; : > "$L"
printf '%s\0' "${ARGS[@]}" > "$OUT/args"
cat > "$OUT/loop.sh" <<LOOP
#!/usr/bin/env bash
mapfile -d '' -t A < "$OUT/args"
env -i WF_M0_OUT="$OUT/map1.txt" setarch -R taskset -c 2 "$DIR/cc-census" "\${A[@]}" || echo "run failed" >> "$L"
for r in \$(seq 3 "$RUNS"); do env -i setarch -R taskset -c 2 "$DIR/cc-census" "\${A[@]}" || echo "run failed" >> "$L"; done
env -i WF_M0_OUT="$OUT/map2.txt" setarch -R taskset -c 2 "$DIR/cc-census" "\${A[@]}" || echo "run failed" >> "$L"
LOOP
chmod +x "$OUT/loop.sh"
cat /proc/loadavg >> "$L"
perf record -q -e ibs_op/cnt_ctl=1/ -c "$PERIOD" -d -W -o "$OUT/p.data" -- "$OUT/loop.sh" 2>> "$L"
cat /proc/loadavg >> "$L"
diff <(grep -E "^[PAES] " "$OUT/map1.txt") <(grep -E "^[PAES] " "$OUT/map2.txt") >> "$L" 2>&1 && echo "table addresses: first and last run agree" >> "$L" || true
cp "$OUT/map2.txt" "$DIR/res/$1.$TAG.map"; cp "$OUT/map1.txt" "$DIR/res/$1.$TAG.first-run.map"
perf report -i "$OUT/p.data" --stats 2>&1 | grep -iE "sample|throttle|lost" >> "$L" || true
perf script -i "$OUT/p.data" -F comm,ip,sym,addr,weight,data_src 2>> "$L" | awk '$1 == "cc-census" { n = NF; ip = $(n-1); if (length(ip) <= 7) { all += 1; if ($0 ~ /OP (LOAD|STORE)/) { w = $(n-2); print $2, $3, w, ip, $n } } } END { print "all_samples_in_compiler", all > "/dev/stderr" }' 2>> "$L" | zstd -q -6 > "$DIR/res/$1.$TAG.samples.zst"
ls -la "$DIR/res/$1.$TAG.samples.zst" >> "$L"
tail -12 "$L"
rm -rf "$OUT"
