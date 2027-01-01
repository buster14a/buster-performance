Z=/home/user/zev-lang/zev; S=/tmp/claude-0/s/040322028272/scratchpad; B=$S/b; E=$S/e; mkdir -p $E; cd $Z
build(){ p=$1
 target/release/zev build --release benchmarks/zev/$p.zev -o $E/$p.zev >/dev/null 2>$B/$p.zev.err || echo zev fail $p
 for v in bo bo3 bc; do clang $B/$p.$v.o -o $E/$p.$v -no-pie; done
 gcc -O3 benchmarks/c/$p.c -o $E/$p.gcc
 gcc -O3 -march=x86-64-v3 benchmarks/c/$p.c -o $E/$p.gcc3
 clang -O2 benchmarks/c/$p.c -o $E/$p.cl2
 clang -O3 -march=x86-64-v3 benchmarks/c/$p.c -o $E/$p.cl3
 clang -O3 -march=x86-64-v3 -fno-vectorize -fno-slp-vectorize -fno-unroll-loops benchmarks/c/$p.c -o $E/$p.cl3nv
}
export -f build; export Z S B E
printf '%s\n' collatz floyd lists loop lru-cache mandelbrot n-queens quicksort sha256 sieve trees vecsum | xargs -P4 -I{} bash -c 'build {}'
