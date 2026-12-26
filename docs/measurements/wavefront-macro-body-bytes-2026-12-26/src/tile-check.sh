set -euo pipefail
base=$1
head=$2
cd "$3"
inc="$(clang -print-resource-dir)/include"
clang -std=gnu17 -O0 -c va_opt_main.c -o main.o
check() {
    local id=$1
    clang -no-pie "$id.o" main.o -lm -lpthread -o "$id.elf"
    "./$id.elf" >"$id.out"
    cmp clang.out "$id.out"
    printf "%s OK, " "$id"
    tail -1 "$id.out"
}
for cc in clang gcc; do
    "$cc" -std=gnu17 -O0 -c -w va_opt.c -o "$cc.o"
    check "$cc"
done
for v in parent4 bdyReady;do
    root=$base; if [[ $v == bdyReady ]];then root=$head;fi
    "$root/buster-wf-cc" -std=gnu17 -isystem "$inc" -w -c va_opt.c -o "$v.o"
    check "$v"
done
cmp parent4.o bdyReady.o
for t in {16..80}; do
    "$head/buster-wf-cc" --tile-target "$t" -std=gnu17 -isystem "$inc" -w -c va_opt.c -o tile.o
    cmp bdyReady.o tile.o
done
echo "65 tile targets identical"
