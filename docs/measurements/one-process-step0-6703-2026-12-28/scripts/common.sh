# common.sh: paths, corpora and arms. Sourced by the scripts beside it.
D=$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd); T=${T:-/dev/shm/6703-claude}; NINJA=${NINJA:-$HOME/.cache/buster/build-tools/cmake-4.4.3-ninja-1.13.2/bin/ninja}; ARMS=()
ROOT=${ROOT:-/var/lib/buster-9700x/corpora/preprocessor-391e729af658}; LUA=${LUA:-$D/lua/src}
CLANG=${CLANG:-$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang}
# new files of the programs under the same paths, so that each hold has its own copy in memory
programs() { mkdir -p "$T/bin"; local f; for f in buster-cc probe stub; do cp "$D/bin/$f" "$T/bin/$f.new" && mv "$T/bin/$f.new" "$T/bin/$f" || return 1; done; }
corpora() { local c; rm -rf "$T/ref"; mkdir -p "$T/ref"; for c in musl lua; do
  python3 "$D/src/prep.py" $c "$T/$c" "$T/bin/buster-cc" "$T/bin/stub" "$ROOT" "$LUA" || return 1
  rm -rf "$T/$c/ref"; mkdir -p "$T/$c/ref" "$T/$c/plans"; cp "$T/$c/build.ninja" "$T/$c/ref/"; (cd "$T/$c/ref" && taskset -c 0-7 "$NINJA" -d keepdepfile -j8 > /dev/null) || return 1; cp -r "$T/$c/ref/obj" "$T/ref/"; done; }
_arm() { A=$T/arms/$2.$1; mkdir -p "$T/arms" "$T/t/$2.$1"; { echo "@name=$1"; echo "@work=$T/$2"; echo "@tree=$T/t/$2.$1"; echo "@state=$3"; [ "$4" = small ] && echo "@thp=off"; } > "$A"; ARMS+=("$A"); }
# ninja_arm NAME CORPUS STATE small|huge build|stub [EVERY]
ninja_arm() { _arm "$1" "$2" "$3" "$4"; cp "$T/$2/$5.ninja" "$T/t/$2.$1/build.ninja"; printf '%s\n' "$NINJA" -j8 > "$A.args"; { echo "@every=${6:-1}"; echo "@cmd=all $A.args"; } >> "$A"; }
# split_arm NAME CORPUS STATE small|huge count|weight pin|all
split_arm() { _arm "$1" "$2" "$3" "$4"; { echo @keepdeps; echo @mkdirs; } >> "$A"; local k; for k in 0 1 2 3 4 5 6 7; do echo "@cmd=$([ "$6" = pin ] && echo $k || echo all) $T/$2/$5$k.args" >> "$A"; done; }
# probe_arm NAME CORPUS STATE small|huge PLAN pin|all [SETTING...]
probe_arm() { local n=$1 c=$2 s=$3 h=$4 p=$5 m=$6; shift 6; _arm "$n" "$c" "$s" "$h"; printf '%s\n' "$T/bin/probe" --probe "$T/$c/plans/$p.plan" stamps=9 $([ "$m" = pin ] && echo pin=1) "$@" > "$A.args"
  case " $* " in *" deps=0 "*) ;; esac; { echo @stamps; echo "@cmd=all $A.args"; } >> "$A"; }
# replay_arm NAME CORPUS STATE PROCESSES: what the stub's copying takes alone
replay_arm() { _arm "$1" "$2" "$3" small; { echo @keepdeps; echo @mkdirs; } >> "$A"; cut -f2 "$T/$2/units" > "$T/$2/objects"; local k; for ((k=0;k<$4;k++)); do printf '%s\n' "$T/bin/stub" --all "$T/$2/objects" $k $4 > "$A.args$k"; echo "@cmd=$k $A.args$k" >> "$A"; done; }
plan() { local c=$1 o=$2; shift 2; (cd "$D/src" && python3 plan.py "$T/$c" "$T/$c/ref/.ninja_log" "$T/$c/plans/$o.plan" "$@"); }
host() { date -u +%T; cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -5; }
