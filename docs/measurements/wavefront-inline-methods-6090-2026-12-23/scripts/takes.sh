#!/bin/bash
# takes.sh SETTING: the calls that A and B inline in each input, from their traces.
s=$1; res=$(clang -print-resource-dir)
rad=(-c -w -mcx16 -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 '-DBUILD_GIT_HASH="5b0d5f6"' -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103 -nostdinc -I../src -I../local $(pkg-config --cflags freetype2) -isystem "$res/include" -isystem /usr/include/x86_64-linux-gnu -isystem /usr/include)
mkdir -p /home/user/w/takes; cd /home/user/w/inputs/raddebugger/build
for m in a b; do
  d=/home/user/w/s2out/opt-$m${s}t
  for u in metagen/metagen_main radbin/radbin_main linker/lnk raddbg/raddbg_main; do
    $d -O2 "${rad[@]}" ../src/$u.c -o /home/user/w/takes/x.o 2> /home/user/w/takes/$m$s-$(basename $u).txt || echo "$m $u failed"; done
  if [ $s = 2 ]; then
    for f in /home/user/w/inputs/corpus/sqlite/sqlite3.c; do $d -O2 -w -c $f -o /home/user/w/takes/x.o 2> /home/user/w/takes/$m$s-$(basename $f .c).txt || echo "$m $f failed"; done
    for f in /home/user/w/inputs/lua/src/*.c; do [ -f $f ] || continue; $d -O2 -w -c $f -o /home/user/w/takes/x.o 2>> /home/user/w/takes/$m$s-lua.tmp; done
    [ -f /home/user/w/takes/$m$s-lua.tmp ] && mv /home/user/w/takes/$m$s-lua.tmp /home/user/w/takes/$m$s-lua.txt
  fi
done
for f in /home/user/w/takes/a$s-*.txt; do n=$(basename $f .txt); n=${n#a$s-}; g=/home/user/w/takes/b$s-$n.txt
  grep "^inl take" $f | sort > /home/user/w/takes/p; grep "^inl take" $g | sort > /home/user/w/takes/q
  echo "$n: A $(wc -l < /home/user/w/takes/p) takes, B $(wc -l < /home/user/w/takes/q), only A $(comm -23 /home/user/w/takes/p /home/user/w/takes/q | wc -l), only B $(comm -13 /home/user/w/takes/p /home/user/w/takes/q | wc -l)"
done
