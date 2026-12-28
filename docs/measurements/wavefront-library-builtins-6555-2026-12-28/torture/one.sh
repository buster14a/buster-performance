# one program: name, then for main cc, head cc, main opt, head opt, clang: pass/refused:why/fail
f=$1; out() {
n=$(basename $f .c); [ "$(basename $(dirname $f))" = ieee ] && n=ieee/$n; d=$(mktemp -d /dev/shm/tXXXX); cd $d; echo -n "$n"
run(){ if ! timeout 20 "$@" -std=gnu17 -c $f -o t.o >e 2>&1; then echo -n "|refused: $(grep -m1 error e | sed 's/^[^ ]* error: //' | cut -c1-90 | tr '|' ' ')"; elif ! gcc t.o -lm -o t >e 2>&1; then echo -n "|link"; else timeout 10 ./t >/dev/null 2>&1; r=$?; [ $r = 0 ] && echo -n "|pass" || echo -n "|exit $r"; fi; rm -f t t.o; }
run /tmp/w/mainb/buster-cc; run /tmp/w/new/buster-cc; run /tmp/w/mainb/buster-opt -O2; run /tmp/w/new/buster-opt -O2; run /root/.cache/buster/toolchain/4444af0bee44de2d/llvm-23.1.4/bin/clang -w -O0
echo; rm -rf $d; }; l=$(out); echo "$l"
