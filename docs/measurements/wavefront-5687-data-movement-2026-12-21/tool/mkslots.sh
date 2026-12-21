#!/usr/bin/env bash
# mkslots.sh BINARY ENGINE_LAYOUT TILE_LAYOUT > slots: every pointer member of the static WfEngine, and the tile's.
set -euo pipefail
bin=$1; eng_layout=$2; tile_layout=$3
base=$(nm "$bin" | awk '$3=="eng"{print $1}')
perl -ne 'BEGIN{$b=hex(shift @ARGV)} if (/^\/\* +(\d+) +\| +8 \*\/ +[A-Za-z_0-9 ]+\*+([a-z_0-9]+);/) { printf "S %s %x\n", $2, $b+$1 }' "$base" "$eng_layout"
for t in tile lazy_tile; do
    slot=$(perl -ne 'BEGIN{$b=hex(shift @ARGV); $t=shift @ARGV} if (/^\/\* +(\d+) +\| +8 \*\/    WfTile \*(\w+);/ && $2 eq $t) { printf "%x\n", $b+$1 }' "$base" "$t" "$eng_layout")
    perl -ne 'BEGIN{$s=shift @ARGV; $t=shift @ARGV} if (/^\/\* +(\d+) +\| +8 \*\/ +[A-Za-z_0-9 ]+\*+([a-z_0-9]+);/) { printf "D %s.%s %s %x\n", $t, $2, $s, $1 }' "$slot" "$t" "$tile_layout"
done
