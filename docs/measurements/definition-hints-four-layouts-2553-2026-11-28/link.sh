#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
mkdir -p images
for pad in 0 16 32 48; do
 printf '.text\n.balign 64\n.space %s,0x90\n.section .note.GNU-stack,"",@progbits\n' "$pad" > "images/pad-$pad.s"
 clang -c "images/pad-$pad.s" -o "images/pad-$pad.o"
done
for side in base head; do
  mkdir -p "images/$side"
  objects=()
  : > "images/$side/lua.kinds"
  for name in lapi lcode lctype ldebug ldo ldump lfunc lgc llex lmem lobject lopcodes lparser lstate lstring ltable ltm lundump lvm lzio lauxlib lbaselib lcorolib ldblib liolib lmathlib loadlib loslib lstrlib ltablib lutf8lib linit lua; do
   objects+=("$side/$name.o")
   cat "$side/$name.tags" >> "images/$side/lua.kinds"
  done
  cp "$side/speedtest1.tags" "images/$side/speedtest1.kinds"
  for pad in 0 16 32 48; do
   clang -no-pie "images/pad-$pad.o" "${objects[@]}" -lm -ldl -o "images/$side/lua-$pad"
   clang -no-pie "images/pad-$pad.o" "$side/speedtest1.o" -lm -o "images/$side/speedtest1-$pad"
   for binary in lua speedtest1; do
    nm -n "images/$side/$binary-$pad" | awk '$3=="luaV_execute"||$3=="sqlite3VdbeExec"' > "images/$side/$binary-$pad.address"
    objdump -d --no-show-raw-insn "images/$side/$binary-$pad" > "images/$side/$binary-$pad.dis"
   done
  done
done
