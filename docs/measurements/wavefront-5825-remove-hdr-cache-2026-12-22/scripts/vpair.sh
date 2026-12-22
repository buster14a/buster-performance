# usage: vpair.sh W CORPUS REPS TAG arm... : several builds in one interleaved hold, 4 (or COPIES) fresh copies each
set -eu; W=$1; c=$2; reps=$3; tag=$4; shift 4; I=$W/inputs; T=/dev/shm/5825-claude; . $W/corp.sh; mkdir -p $W/out $T/{lua,musl,sql}
export EXCLUSIVE_OWNER=claude-5825 EXCLUSIVE_TITLE="Remove Wavefront's --hdr-cache (#5825): layout variants" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/5825
case $c in lua33) a=("${luaf[@]}" "${lua_files[@]}"); d=$T/lua;; musl1336) a=("${muslf[@]}" "${musl_files[@]}"); d=$T/musl;; sqlite3) a=("${sqf[@]}" $corpus/sqlite/sqlite3.c -o $T/sql/s.o); d=$T/sql;; esac
args=(); for b in "$@"; do [ ${#args[@]} = 0 ] || args+=(:::); args+=($b $W/bin/$b "${a[@]}"); done
o=$W/out/$c-$tag; $HOME/buster-fast-bench/exclusive.sh timeout -k 5 115 $W/bin/wf_bench --cpu 2 --reps $reps --repeat 2 --sibling-max 2 -C $d --copies ${COPIES:-4} --copy-dir $T --raw $o.raw --pair -- "${args[@]}" > $o.txt 2> $o.err; echo "$c-$tag rc=$?"
