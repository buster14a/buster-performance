set -euo pipefail
out=/workspace/c2-work/initial/references
units=/workspace/c2-src/tests/wavefront/values
cd "$out"
sed -n '/^int ac_arr\[10\];$/p' "$units/addr_const.c" > addr_const/excerpt.c
sed -n '/^int cr_int(int v)$/,/^}/p' "$units/case_range.c" > case_range/excerpt.c
sed '/^\/\/ Static objects whose values say it/,$d' "$units/function_truth.c" > function_truth/excerpt.c
for unit in addr_const case_range function_truth; do
    cd "$out/$unit"
    gcc -std=gnu17 -O0 -w -c excerpt.c -o gcc-excerpt.o
    clang -pthread observe.o gcc-excerpt.o -lm -o gcc-excerpt
    ./gcc-excerpt > gcc-excerpt.out
    echo "$unit: $(cat gcc-excerpt.out)"
done
cd "$out/function_truth"
clang -std=gnu17 -O0 -Wall -Wextra -Werror -I"$units" -DBUSTER_C2_function_truth -DBUSTER_C2_STRONG -c /workspace/c2-performance/docs/measurements/wavefront-c2-5715-2026-12-27/observe.c -o strong.o
for compiler in wf clang gcc-excerpt; do
    obj=../../base/objects/function_truth-$compiler.o
    if test "$compiler" = gcc-excerpt; then obj=gcc-excerpt.o; fi
    clang -pthread strong.o "$obj" -lm -o strong-"$compiler"
    ./strong-"$compiler" > strong-"$compiler".out
    cat strong-"$compiler".out
done
cd "$out/init_addr"
for compiler in wf clang gcc; do
    obj=../../base/objects/init_addr-$compiler.o
    if test "$compiler" = gcc; then obj=gcc.o; fi
    clang -pthread -no-pie -Wl,-Tdata=0x600000 observe.o "$obj" -lm -o far-"$compiler"
    ./far-"$compiler" > far-"$compiler".out
    cat far-"$compiler".out
done
readelf -SW far-wf | grep -E '\.(text|data) '
