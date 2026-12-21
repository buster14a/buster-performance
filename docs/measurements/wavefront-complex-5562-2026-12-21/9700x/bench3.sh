#!/bin/bash
# 5562 A/B on the 9700X: wf_bench --pair of main (b5086bc) vs head buster-wf-cc, one lock hold per run.
set -u
D=$HOME/buster-fast-bench/5562-claude
X="env EXCLUSIVE_OWNER=claude-5562 EXCLUSIVE_TITLE=Wavefront_complex_types_5562 EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/5562 $HOME/buster-fast-bench/exclusive.sh"
cd $D || exit 1
chmod +x bin/*
$D/bin/wf_bench --self-test > selftest.txt 2>&1 || { echo "wf_bench self-test failed"; exit 1; }
corpus=$D/inputs/corpus
if [ ! -d inputs ]; then
  mkdir -p inputs && $X timeout 300 cp -a --reflink=auto $HOME/buster-fast-bench/5669-claude/inputs/corpus $HOME/buster-fast-bench/5669-claude/inputs/lua inputs/ || exit 1
fi
musl_files=(); musl_all=()
declare -A musl_seen=()
for pass in 0 1; do
  while IFS= read -r sub; do
    dir="$sub"; [ "$pass" -eq 0 ] && dir="$sub/x86_64"
    [ -d "$dir" ] || continue
    while IFS= read -r file; do
      base="${file##*/}"
      if [ -z "${musl_seen[$base]:-}" ]; then musl_seen[$base]=1; musl_all+=("$file"); case "$file" in */src/complex/*) ;; *) musl_files+=("$file") ;; esac; fi
    done < <(find "$dir" -maxdepth 1 -type f -name '*.c' | LC_ALL=C sort)
  done < <(find "$corpus/libc/musl/src" -mindepth 1 -maxdepth 1 -type d | LC_ALL=C sort)
done
echo "musl ${#musl_files[@]} non-complex, ${#musl_all[@]} all"
lua_files=(); while IFS= read -r f; do lua_files+=("$f"); done < <(find $D/inputs/lua/src -maxdepth 1 -type f -name '*.c' ! -name luac.c | LC_ALL=C sort)
echo "lua ${#lua_files[@]}"
mi=(-w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 -I$corpus/libc/musl/arch/x86_64 -I$corpus/libc/musl/arch/generic -I$corpus/musl-generated/obj/src/internal -I$corpus/libc/musl/src/include -I$corpus/libc/musl/src/internal -I$corpus/musl-generated/obj/include -I$corpus/libc/musl/include -c)
T=$(mktemp -d /dev/shm/wf5562.XXXXXX); mkdir -p $T/sq $T/mu $T/lu $T/eq/a $T/eq/b
# Identical objects for inputs without complex types (one hold).
printf '%s\n' "${musl_files[@]}" > musl.list; printf '%s\n' "${lua_files[@]}" > lua.list
cat > eq.sh <<EQEOF
#!/bin/bash
set -e
mapfile -t mf < $D/musl.list; mapfile -t lf < $D/lua.list
for arm in base head; do
  dir=$T/eq/\$arm; [ \$arm = base ] && dir=$T/eq/a || dir=$T/eq/b
  cd \$dir
  $D/bin/buster-wf-cc-\$arm -w -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -I$corpus/sqlite $corpus/sqlite/sqlite3.c -o sqlite3.o
  $D/bin/buster-wf-cc-\$arm ${mi[*]} "\${mf[@]}"
  $D/bin/buster-wf-cc-\$arm -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c "\${lf[@]}"
done
EQEOF
chmod +x eq.sh
$X timeout 300 ./eq.sh > eq.log 2>&1; echo "eq build exit $?" >> eq.log
(cd $T/eq/a && ls | wc -l; cd $T/eq/b && ls | wc -l; diff -rq $T/eq/a $T/eq/b && echo IDENTICAL) >> eq.log 2>&1
(cd $T/eq/b && sha256sum sqlite3.o) >> eq.log
B=(--cpu 2 --reps 31 --repeat 2 --sibling-max 2)
$X timeout 600 $D/bin/wf_bench "${B[@]}" --bytes 9507037 -C $T/sq --raw sqlite.raw --pair -- main $D/bin/buster-wf-cc-base -w -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -I$corpus/sqlite $corpus/sqlite/sqlite3.c -o $T/sq/a.o ::: head $D/bin/buster-wf-cc-head -w -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -I$corpus/sqlite $corpus/sqlite/sqlite3.c -o $T/sq/b.o > sqlite.txt 2>&1; echo "exit $?" >> sqlite.txt
$X timeout 600 $D/bin/wf_bench "${B[@]}" -C $T/mu --raw musl.raw --pair -- main $D/bin/buster-wf-cc-base "${mi[@]}" "${musl_files[@]}" ::: head $D/bin/buster-wf-cc-head "${mi[@]}" "${musl_files[@]}" > musl.txt 2>&1; echo "exit $?" >> musl.txt
$X timeout 600 $D/bin/wf_bench "${B[@]}" -C $T/lu --raw lua.raw --pair -- main $D/bin/buster-wf-cc-base -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c "${lua_files[@]}" ::: head $D/bin/buster-wf-cc-head -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c "${lua_files[@]}" > lua.txt 2>&1; echo "exit $?" >> lua.txt
# head alone on all 1,336 musl units (src/complex included).
$X timeout 300 $D/bin/wf_bench --cpu 2 --reps 11 --sibling-max 2 -C $T/mu -- $D/bin/buster-wf-cc-head "${mi[@]}" "${musl_all[@]}" > musl1336.txt 2>&1; echo "exit $?" >> musl1336.txt
rm -rf $T
echo done > done.txt
