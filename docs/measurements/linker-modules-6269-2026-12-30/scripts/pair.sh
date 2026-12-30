#!/bin/bash
# pair.sh build | foreign ROUNDS | floors PART ROUNDS: the two benchmarks whose code differs, from main's build and from 4b's, in turn
D=/home/david/buster-fast-bench/claude-6269-gates; export PATH=$D/tools/bin:$PATH CLANG=$D/tools/bin/clang BUSTER_TOOLCHAIN=path BUSTER_HOST_ARCH=vector; O=$D/pair; mkdir -p $O; p=$1; shift
if [ $p = build ]; then
    for w in srcmain src4b; do (cd $D/$w && ./build.sh --config Release > $O/$w.log 2>&1; echo "$w: $(git rev-parse --short HEAD), exit $?"; cp build/cmake/vector/Release/compiler $O/$w); done
else
    t=$(mktemp -d /dev/shm/claude-6269-XXXX); trap 'rm -rf "$t"' EXIT; export TMPDIR=$t
    case $p in foreign) a="benchmark-foreign"; n=foreign; r=$1; cpu="taskset -c 2";; floors) case $1 in files) x="--only files --size-kb 4096";; threads) x="--only threads --size-kb 65536";; *) x="--only $1";; esac; a="benchmark-floors --directory $t $x"; n=floors-$1; r=$2; cpu="";; esac
    cd $D/src4b; rm -f $O/$n.*; for i in $(seq $r); do k=0; for w in srcmain src4b src4b srcmain; do k=$((k + 1)); $cpu $O/$w $a > $O/$n.$i.$k.$w 2>&1 || echo "$w $n: exit $?"; done; done; echo "$n: $r rounds, $SECONDS s"
fi
