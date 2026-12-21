#!/bin/bash
# One hold: link-foreign's command line for each input, from the clang driver's own ld line (clang -###), one
# argument a line with VARIANT, LANES and OUTPUT to fill in; then one link of each variant, to see that it links.
set -u
D=$HOME/buster-fast-bench/inflate-census-claude
O=/dev/shm/inflate-census-claude
cd $D || exit 1
mkdir -p $O
mk()
{
    local name=$1; shift
    local line
    line=$(/usr/bin/clang -### "$@" -o OUTPUT 2>&1 | tail -1)
    eval "local a=($line)"
    {
        printf '%s\n' tree/build/compiler link-foreign --lanes LANES
        printf '%s\n' "${a[@]:1}" | sed "s#inputs/$name/none/#inputs/$name/VARIANT/#"
    } > results/link-$name.args
}
mk sqlite inputs/sqlite/none/shell.o inputs/sqlite/none/sqlite3.o -lm
mk self -static inputs/self/none/*.o $(cat results/self-libs.txt 2>/dev/null)
for input in sqlite self; do
    for v in none zl zg; do
        mapfile -t args < results/link-$input.args
        args=("${args[@]//VARIANT/$v}"); args=("${args[@]//LANES/1}"); args=("${args[@]//OUTPUT/$O/$input-$v-try.out}")
        "${args[@]}" > results/try-$input-$v.txt 2>&1
        echo "$input $v exit $? $(stat -c %s $O/$input-$v-try.out 2>/dev/null) $(sha256sum < $O/$input-$v-try.out 2>/dev/null | cut -c1-16)"
        head -5 results/try-$input-$v.txt
    done
done
$O/sqlite-zl-try.out -version 2>&1 | head -1
rm -f $O/*-try.out
