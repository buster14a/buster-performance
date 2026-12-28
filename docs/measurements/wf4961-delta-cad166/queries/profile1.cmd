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
taskset -c 2 perf --version
taskset -c 2 perf list --details | grep -iE -A 2 '(l2_cache_req_stat|l2_request_g1\..*dc|l2_pf_hit_l2|ls_dmnd_fills_from_sys|ic_cache_fill_l2|ic_tag_hit_miss|l2_miss|ibs_op)' | head -240 || true
r="$O/samp"
run=$(cat <<'EOF'
set -eu
n=$1
shift
for ((i=0;i<n;++i)); do
    "$@"
done
EOF
)
if taskset -c 2 perf record -q --no-buildid -o "$r" -c 100003 -e cycles:u -j any,u -- bash -c "$run" _ 14 "$D/main" "${sql[@]}" -o "$O/s.o"; then
    echo 'brstack start'
    taskset -c 2 perf script -i "$r" -F comm,brstack | awk '$1=="main" {print $2}'
    echo 'brstack end'
else
    echo 'LBR not supported'
fi
if test -f "$r"; then unlink "$r"; fi
if test -f "$O/s.o"; then unlink "$O/s.o"; fi
if taskset -c 2 perf record -q --no-buildid -o "$r" -c 1009 -e branch-misses:u -- bash -c "$run" _ 28 "$D/main" "${sql[@]}" -o "$O/s.o"; then
    echo 'skid start'
    taskset -c 2 perf script -i "$r" -F comm,ip | awk '$1=="main" {print $2}'
    echo 'skid end'
else
    echo 'branch sampling failed'
fi
if test -f "$r"; then unlink "$r"; fi
if test -f "$O/s.o"; then unlink "$O/s.o"; fi
