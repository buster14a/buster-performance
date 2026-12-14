#!/bin/bash
# Per-function hashes of an object's code, addresses and relocation targets stripped: "name hash".
objdump -d --no-show-raw-insn -r "$1" | awk '
/^[0-9a-f]+ <.*>:$/ { if (name != "") print name, body; name = $2; gsub(/[<>:]/, "", name); body = ""; next }
/^ +[0-9a-f]+:/ { line = $0; sub(/^ +[0-9a-f]+:\t/, "", line); gsub(/[0-9a-f]+ <[^>]*>/, "X", line); gsub(/0x[0-9a-f]+/, "N", line); body = body ";" line }
END { if (name != "") print name, body }' | while read -r n b; do printf '%s %s\n' "$n" "$(printf '%s' "$b" | md5sum | cut -c1-12)"; done
