#!/bin/sh
# #4820 variants: incremental Release rebuilds of the fix tree (masked store -> inline two stores -> out-of-line helper),
# each build its own lock hold, each binary kept; then measure2.sh under one hold.
export EXCLUSIVE_OWNER=claude-4820 EXCLUSIVE_TITLE="#4820 assembler fixup fields cleared by masked stores" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/4820
D="$HOME/buster-fast-bench/4820-claude"
cd "$D/fix" || exit 1
cp build/compiler "$D/compiler-masked"
cp "$D/base/build/compiler" "$D/compiler-base"
patch -p1 < "$D/v2.patch" || exit 1
timeout -k 5 900 "$HOME/buster-fast-bench/exclusive.sh" ./build.sh --config Release > "$D/v2.build.log" 2>&1
echo "v2 build exit=$?" >> "$D/status2"
cp build/compiler "$D/compiler-v2"
sed -i 's/^static void asm_clear_field(uint8_t\* field, uint32_t width)$/static __attribute__((noinline)) void asm_clear_field(uint8_t* field, uint32_t width)/' src/buster/compiler/assembler.c
grep -c "noinline)) void asm_clear_field" src/buster/compiler/assembler.c >> "$D/status2"
timeout -k 5 900 "$HOME/buster-fast-bench/exclusive.sh" ./build.sh --config Release > "$D/v3.build.log" 2>&1
echo "v3 build exit=$?" >> "$D/status2"
cp build/compiler "$D/compiler-v3"
cd "$D" || exit 1
timeout -k 5 600 "$HOME/buster-fast-bench/exclusive.sh" "$D/measure2.sh" > "$D/measure2.log" 2>&1
echo "measure2 exit=$?" >> "$D/status2"
cd "$D/fix" || exit 1
timeout -k 5 600 "$HOME/buster-fast-bench/exclusive.sh" ./build/compiler test-assembler --cross-check > "$D/v3.cross-check.log" 2>&1
echo "v3 cross-check exit=$?" >> "$D/status2"
echo all-done >> "$D/status2"
