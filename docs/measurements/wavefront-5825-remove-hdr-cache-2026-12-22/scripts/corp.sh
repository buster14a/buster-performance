# Sourced with I=inputs dir. Corpus argument lists as .github/workflows/9700x.yml's Wavefront throughput step has them.
corpus=$I/corpus; ctest=$I/c-testsuite/tests/single-exec; m=$corpus/libc/musl
mapfile -t lua_files < <(find $I/lua/src -maxdepth 1 -type f -name '*.c' ! -name luac.c | LC_ALL=C sort)
mapfile -t ct_files < <(find $ctest -maxdepth 1 -type f -name '*.c' | LC_ALL=C sort)
musl_files=(); declare -A musl_seen=()
for pass in 0 1; do while IFS= read -r sub; do dir=$sub; [ $pass = 0 ] && dir=$sub/x86_64; [ -d $dir ] || continue
  while IFS= read -r f; do b=${f##*/}; [ -n "${musl_seen[$b]:-}" ] || { musl_seen[$b]=1; musl_files+=("$f"); }; done < <(find $dir -maxdepth 1 -type f -name '*.c' | LC_ALL=C sort)
done < <(find $m/src -mindepth 1 -maxdepth 1 -type d | LC_ALL=C sort); done
[ ${#lua_files[@]} = 33 ] && [ ${#musl_files[@]} = 1336 ] && [ ${#ct_files[@]} = 220 ] || { echo "bad corpus counts" >&2; exit 1; }
rb=$I/raddebugger/build; mkdir -p $rb
sqf=(-w -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -I$corpus/sqlite)
luaf=(-w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c)
muslf=(-w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 -I$m/arch/x86_64 -I$m/arch/generic -I$corpus/musl-generated/obj/src/internal -I$m/src/include -I$m/src/internal -I$corpus/musl-generated/obj/include -I$m/include -c)
if [ -d "$I/headers/gui" ]; then gi=(-I../../headers/gui/freetype2 -I../../headers/gui/libpng16 -isystem ../../headers/gui -isystem ../../headers/clang -isystem ../../headers/system)
else gi=($(pkg-config --cflags freetype2) -isystem $(clang -print-resource-dir)/include -isystem /usr/include/x86_64-linux-gnu -isystem /usr/include); fi
radf=(-c -w -O0 -mcx16 -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 '-DBUILD_GIT_HASH="5b0d5f6"' -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103 -nostdinc -I../src -I../local "${gi[@]}")
