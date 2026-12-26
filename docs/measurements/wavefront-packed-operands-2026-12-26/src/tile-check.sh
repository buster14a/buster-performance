set -euo pipefail
base=$1
head=$2
cd "$3"
inc="$(clang -print-resource-dir)/include"
clang -std=gnu17 -O0 -c lazy_member_main.c -o main.o
check() {
    local id=$1
    clang -no-pie "$id.o" main.o -lm -lpthread -o "$id.elf"
    "./$id.elf" >"$id.out"
    cmp clang.out "$id.out"
    printf "%s OK, " "$id"
    tail -1 "$id.out"
}
for cc in clang gcc; do
    "$cc" -std=gnu17 -O0 -c -w lazy_member.c -o "$cc.o"
    check "$cc"
done
for v in parent3 fReady;do
    root=$base; if [[ $v == fReady ]];then root=$head;fi
    "$root/buster-wf-cc" -std=gnu17 -isystem "$inc" -w -c lazy_member.c -o "$v.o"
    check "$v"
    "$root/buster-wf-opt" -std=gnu17 -isystem "$inc" -w -c lazy_member.c -O2 --opt-verify --opt-report -o "$v-opt.o"
    check "$v-opt"
done
cmp parent3.o fReady.o
cmp parent3-opt.o fReady-opt.o
for t in {16..80}; do
    "$head/buster-wf-cc" --tile-target "$t" -std=gnu17 -isystem "$inc" -w -c lazy_member.c -o tile.o
    cmp fReady.o tile.o
done
echo "65 tile targets identical"
