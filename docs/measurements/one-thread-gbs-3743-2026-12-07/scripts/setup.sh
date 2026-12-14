#!/bin/bash
# Inputs and command lists for the four corpora (SQLite, the RAD Debugger, Lua, musl), for runset2.
set -euo pipefail
D=~/buster-fast-bench/3743-opencode-gbs
O=/dev/shm/opencode-gbs/o
C=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
cd $D
mkdir -p inputs lists $O/sqlite $O/rad $O/lua $O/musl $O/muslw
[ -d inputs/lua-5.4.8 ] || cp -r ~/buster-fast-bench/1213-claude/lua-5.4.8 inputs/
[ -d inputs/raddebugger-tape-5b0d5f6 ] || cp -r ~/buster-fast-bench/3743-claude-rad/raddebugger-tape-5b0d5f6 inputs/
(cd inputs/raddebugger-tape-5b0d5f6 && sha256sum --quiet --check SHA256SUMS && echo rad-ok)
[ -f runset2.c ] || cp ~/buster-fast-bench/tape-claude-ky3spc/runset2.c .
cc -O2 -o runset2 runset2.c
S=$D/corpus/sqlite
printf '0a409f1633283fa31a9126b11fbfd64a1991c5d30defad07e5745d4667f5e23d  %s\n' $S/sqlite3.c | sha256sum --check
t=$'\t'
echo "$O/sqlite${t}-c${t}-DSQLITE_OMIT_LOAD_EXTENSION${t}-DSQLITE_THREADSAFE=0${t}-DSQLITE_ENABLE_MEMSYS5${t}-DSQLITE_ENABLE_RTREE${t}-I$S${t}$S/sqlite3.c${t}-o${t}$O/sqlite/sqlite3.o" > lists/sqlite.list
R=$D/inputs/raddebugger-tape-5b0d5f6
( cd $R/raddebugger/build; source ../../options.sh
  for u in "${rad_units[@]}"; do
      line="$R/raddebugger/build"
      for a in "${rad_flags[@]}"; do [ "$a" = --tape ] || line+="$t$a"; done
      line+="$t../src/$u.c$t-o$t$O/rad/$(basename $u).o"
      echo "$line"
  done ) > lists/rad.list
for f in inputs/lua-5.4.8/src/*.c; do
    case $(basename $f) in lua.c|luac.c|onelua.c) ;; esac
    echo "$O/lua${t}-std=gnu99${t}-DLUA_COMPAT_5_3${t}-DLUA_USE_LINUX${t}-c${t}$D/$f${t}-o${t}$(basename $f .c).o"
done > lists/lua.list
# musl: the comparison's 1,355 lines as they are (no -w: what a build's own command does), and with -w.
sed -e 's|^[^ ]* --tape ||' -e "s| |$t|g" -e "s|^|$O/musl$t|" ~/buster-fast-bench/3743-claude/small/lists/musl.new-tape > lists/musl.list
sed -e "s|^$O/musl$t|$O/muslw$t-w$t|" lists/musl.list > lists/muslw.list
wc -l lists/*.list
head -c 400 lists/lua.list; echo; head -1 lists/rad.list | cut -c1-500
# main files' bytes
for l in sqlite rad lua musl; do
    tr '\t' '\n' < lists/$l.list | grep '\.c$' | (cd $R/raddebugger/build; xargs stat -c %s) | awk -v l=$l '{s += $1} END {print l, "main-file bytes", s, "units", NR}'
done
