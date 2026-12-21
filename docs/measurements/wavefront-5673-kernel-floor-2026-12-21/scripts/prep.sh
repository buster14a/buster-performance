#!/usr/bin/env bash
set -euo pipefail
W=$HOME/buster-fast-bench/5673-claude
mkdir -p "$W/small" "$W/out"
printf 'int x;\n' > "$W/small/intx.c"
printf '#include <stdio.h>\nint main(void){printf("hi\\n");return 0;}\n' > "$W/small/hello.c"
sed "s|/home/david/buster-fast-bench/5270-agy/inputs|$W/inputs|" ~/buster-fast-bench/5270-agy/inputs/lua33.list > "$W/lua33.list"
cp ~/buster-fast-bench/5270-agy/inputs/musl1336.list "$W/musl1336.list"
wc -l "$W/lua33.list" "$W/musl1336.list"; head -1 "$W/lua33.list"; ls "$(head -1 "$W/lua33.list")" "$(head -1 "$W/musl1336.list")"
