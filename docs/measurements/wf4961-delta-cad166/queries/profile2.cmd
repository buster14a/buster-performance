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
measure_profile() {
    local group=$1
    local loops=$2
    shift 2
    echo profile "$group"
    for ev in '{l2_cache_req_stat.dc_access_in_l2:u,l2_cache_req_stat.dc_hit_in_l2:u,l2_cache_req_stat.ic_fill_miss:u,l2_cache_req_stat.ic_hit_in_l2:u}' '{ls_dmnd_fills_from_sys.all:u,ls_dmnd_fills_from_sys.dram_io_all:u,ls_dmnd_fills_from_sys.local_ccx:u,l2_pf_hit_l2.l1_dc_hwpf:u}'; do
        if taskset -c 2 perf stat -o "$O/c" -x, -r 5 -e "$ev" -- "$D/main" "$@" -o "$O/s.o"; then
            cat "$O/c"
        else
            echo 'counter set unavailable'
        fi
        if test -f "$O/c"; then unlink "$O/c"; fi
    done
    taskset -c 2 perf record -q --no-buildid -o "$r" -c 30109 -e cycles:u -j any,u -- bash -c "$run" _ "$loops" "$D/main" "$@" -o "$O/s.o"
    taskset -c 2 perf script -i "$r" -F comm,brstack | taskset -c 2 awk '$1=="main" {n[NF-1]++;for(i=2;i<=NF;i++){split($i,v,"/");if(v[1]~/^0x[0-9a-f]{6}$/ && v[2]~/^0x[0-9a-f]{6}$/){key=v[1];b[key]++;m[key]+=v[3]=="M"; if(i>2) {s[key]++;sm[key]+=v[3]=="M"}}}} END{for(k in n)print "depth",k,n[k];for(k in b)print "take",k,b[k]+0,m[k]+0,s[k]+0,sm[k]+0}'
    unlink "$r"
    unlink "$O/s.o"
}
measure_profile sqlite 55 "${sql[@]}"
cd "$I/raddebugger/build"
measure_profile raddbg 16 "${rad[@]}" -c ../src/raddbg/raddbg_main.c
