set -eu
export LC_ALL=C
export BUSTER_CAMPAIGN_DIRECTORY=$PWD
D=$PWD
I=$D/inputs
O=$(mktemp -d /dev/shm/wf4961-cad166.XXXXXXXX)
trap 'rmdir "$O" 2>/dev/null || true' EXIT
d=$I/corpus/sqlite
sql=(-c -w -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -I"$d" "$d/sqlite3.c")
rad=(-w -O0 -mcx16 -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 '-DBUILD_GIT_HASH="5b0d5f6"' -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103 -nostdinc -I../src -I../local $(pkg-config --cflags freetype2) -isystem "$(clang -print-resource-dir)/include" -isystem /usr/include/x86_64-linux-gnu -isystem /usr/include)
T=$(mktemp -d "$D"/bin.XXXXXXXX)
cp --reflink=never main "$T/a0"
cp --reflink=never t-main "$T/a1"
cp --reflink=never harbor2 "$T/a2"
cp --reflink=never t-harbor2 "$T/a3"
sha256sum "$T"/a* >&2
taskset -c 2 ./cold2 inputs time 16 all --arms 4 "$T"/a* 9>"$O/driver.bin"
test "$(stat -c %s "$O/driver.bin")" -eq 19065024
od -A n -v -tu8 -w352 "$O/driver.bin" | awk 'BEGIN{OFS="\t"} NF!=44 || $42!=19 || !$44{exit 3} {printf "child";for(j=1;j<=44;++j)printf "\t%s",$j;printf "\n"}'
unlink "$O/driver.bin"
for a in "$T"/a*; do unlink "$a"; done; rmdir "$T"
