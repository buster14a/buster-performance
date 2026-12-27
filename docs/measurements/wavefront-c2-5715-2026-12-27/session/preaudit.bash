set -euo pipefail
out=/workspace/c2-work/initial
src=/workspace/c2-src
cd /workspace/c2-performance/docs/measurements/wavefront-c2-5715-2026-12-27
tool=$(sha256sum "$src"/build/wf_objcheck | cut -d' ' -f1)
audit=$(mktemp -d "$out"/audit-XXXXXX)
cd "$audit"
for item in objects replay gate checker.rc gates.rc; do ln -s "$out"/B1/$item .; done
cp "$out"/B1/{checker.jsonl,gates.log} .
cd /workspace/c2-performance/docs/measurements/wavefront-c2-5715-2026-12-27
"$src"/build/pair B1 "$audit" "$tool" > /dev/null
negative() {
    local rc=0
    "$src"/build/pair B1 "$audit" "$tool" > "$audit/$1.out" 2> "$audit/$1.err" || rc=$?
    test "$rc" = 1 || { echo "false negative $1 ($rc)"; exit 1; }
    printf '%s\t%s\n' "$1" "$(tail -1 "$audit/$1.err")"
}
{ head -1 "$out/B1/checker.jsonl"; tail -n +3 "$out/B1/checker.jsonl"; } > "$audit/checker.jsonl"
negative missing
{ head -1 "$out/B1/checker.jsonl"; head -1 "$out/B1/checker.jsonl"; tail -n +3 "$out/B1/checker.jsonl"; } > "$audit/checker.jsonl"
negative duplicate
sed '1s/"object_sha256":"./"object_sha256":"Z/' "$out/B1/checker.jsonl" > "$audit/checker.jsonl"
negative object_hash
sed '1s/"producer_sha256":"./"producer_sha256":"Z/' "$out/B1/checker.jsonl" > "$audit/checker.jsonl"
negative producer_hash
sed '1s/"tool_sha256":"./"tool_sha256":"Z/' "$out/B1/checker.jsonl" > "$audit/checker.jsonl"
negative tool_hash
sed '1s/"fallbacks":\[\]/"fallbacks":[{}]/' "$out/B1/checker.jsonl" > "$audit/checker.jsonl"
negative fallback
cp "$out/B1/checker.jsonl" "$audit/checker.jsonl"
sed '/^==> GATE \[self\]:/i ==> GATE [objcheck]: PASS' "$out/B1/gates.log" > "$audit/gates.log"
negative objcheck_in_baseline
echo "$audit"
