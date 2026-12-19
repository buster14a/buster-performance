#!/usr/bin/env bash
# Is lnk.o the same from run to run with one binary?
set -euo pipefail
WORK="$HOME/buster-fast-bench/4961-claude-lookahead"
CEN="$HOME/buster-fast-bench/census-5491-fb-semantic-bmiss"
RAD="$CEN/corpora/rad/raddebugger"
HDR="$CEN/corpora/rad/headers"
RADF=(-c -w -O0 -mcx16 -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 '-DBUILD_GIT_HASH="5b0d5f6"' -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103 -nostdinc -I"$RAD/src" -I"$RAD/local" -I"$HDR/gui/freetype2" -I"$HDR/gui/libpng16" -isystem "$HDR/gui" -isystem "$HDR/clang" -isystem "$HDR/system")
TMP="/dev/shm/la4961_det_$$"
mkdir -p "$TMP/a" "$TMP/b"
trap 'rm -rf "$TMP"' EXIT
B="$WORK/bin/base/cc-p0"
(cd "$TMP/a" && "$B" "${RADF[@]}" "$RAD/src/linker/lnk.c" -o "$TMP/a/lnk.o")
(cd "$TMP/a" && "$B" "${RADF[@]}" "$RAD/src/linker/lnk.c" -o "$TMP/a/lnk2.o")
sleep 2
(cd "$TMP/b" && "$B" "${RADF[@]}" "$RAD/src/linker/lnk.c" -o "$TMP/b/lnk.o")
sha256sum "$TMP"/a/lnk.o "$TMP"/a/lnk2.o "$TMP"/b/lnk.o
cmp -l "$TMP/a/lnk.o" "$TMP/a/lnk2.o" | wc -l
cmp -l "$TMP/a/lnk.o" "$TMP/b/lnk.o" | head -20
cmp -l "$TMP/a/lnk.o" "$TMP/b/lnk.o" | wc -l
off=$(cmp -l "$TMP/a/lnk.o" "$TMP/b/lnk.o" | head -1 | awk '{print $1}')
if [[ -n "$off" ]]; then
  readelf -SW "$TMP/a/lnk.o" | awk -v o="$off" '$0 ~ /PROGBITS|STRTAB|SYMTAB|RELA|NOBITS/ {print}' | head -30
  dd if="$TMP/a/lnk.o" bs=1 skip=$((off - 33)) count=96 2>/dev/null | xxd
  dd if="$TMP/b/lnk.o" bs=1 skip=$((off - 33)) count=96 2>/dev/null | xxd
fi
grep -n "__TIME__\|__DATE__\|__TIMESTAMP__" -r "$RAD/src/linker" "$RAD/src/base" | head
