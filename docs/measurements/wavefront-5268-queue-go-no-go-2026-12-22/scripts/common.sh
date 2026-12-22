D=$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)
CLANG=$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang
CORP=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
T=/dev/shm/5268-queue-claude
MUSLF=(-w -std=c99 -D_XOPEN_SOURCE=700 -I"$CORP/libc/musl/arch/x86_64" -I"$CORP/libc/musl/arch/generic" -I"$CORP/musl-generated/obj/src/internal" -I"$CORP/libc/musl/src/include" -I"$CORP/libc/musl/src/internal" -I"$CORP/musl-generated/obj/include" -I"$CORP/libc/musl/include" -c)
LUAF=(-w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c)
mapfile -t MUSL_FILES < "$D/musl1336.list"
mapfile -t LUA_FILES < <(ls "$D"/inputs/lua/src/*.c | grep -v '/luac\.c$')
corpus() { if [ "$1" = musl ]; then FLAGS=("${MUSLF[@]}"); FILES=("${MUSL_FILES[@]}"); else FLAGS=("${LUAF[@]}"); FILES=("${LUA_FILES[@]}"); fi; }
# one CORPUS NAME BINARY [probe arguments...]: an arm of one invocation, on CPU 0
one() { local c=$1 n=$2 b=$3; shift 3; corpus "$c"; mkdir -p "$W/$n.d"; { echo "$b"; [ $# -gt 0 ] && printf '%s\n' "$@"; printf '%s\n' "${FLAGS[@]}" "${FILES[@]}"; } > "$W/$n.args"
  { echo "@name=$n"; echo "@cmd=0 $W/$n.d $W/$n.args"; } > "$W/$n.arm"; ARMS+=("$W/$n.arm"); NAMES+=("$n"); }
# split CORPUS NAME BINARY: eight processes, contiguous shares, small pages
split() { local c=$1 n=$2 b=$3 i k t; corpus "$c"; t=${#FILES[@]}; { echo "@name=$n"; echo "@thp=off"; } > "$W/$n.arm"
  for ((i=0;i<8;i++)); do mkdir -p "$W/$n.d$i"; { echo "$b"; printf '%s\n' "${FLAGS[@]}"; } > "$W/$n.a$i"; echo "@cmd=$i $W/$n.d$i $W/$n.a$i" >> "$W/$n.arm"; done
  for ((k=0;k<t;k++)); do echo "${FILES[$k]}" >> "$W/$n.a$((k*8/t))"; done; ARMS+=("$W/$n.arm"); NAMES+=("$n"); }
digest() { find "$W" -path "$W/$1.d*" -name '*.o' -printf '%f %p\n' | sort | while read -r f p; do echo "$(sha256sum < "$p" | cut -d' ' -f1) $f"; done | sha256sum | cut -c1-16; }
check() { local n ref got rc=0; ref=$(digest "${NAMES[0]}"); for n in "${NAMES[@]}"; do got=$(digest "$n"); echo "objects $n $(find "$W" -path "$W/$n.d*" -name '*.o' | wc -l) $got $([ "$got" = "$ref" ] && echo same || { echo DIFFERENT; })"; [ "$got" = "$ref" ] || rc=1; done; return $rc; }
host() { cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -6; }
