#!/bin/bash
# chain9.sh: main (fm), main with fh4.patch (fh5) and main with fh6.patch (fh6), each linked again with the code of
# main_unit_executable.c (the unit of the foreign linker) 16, 32 and 48 bytes later, which moves its functions within
# their 64-byte lines (main.c's shifts are multiples of 64 and don't), then one gate of the small input with the three
# builds at all eight placements. Each step takes the lock itself.
cd ~/buster-fast-bench/3453-index-claude-fable || exit 1
export EXCLUSIVE_OWNER=claude-fable-3453 EXCLUSIVE_TITLE='foreign header and symbol reports' EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3453
rm -f chain9.status lines.txt
for name in fm fh5 fh6; do
    rm -rf lines-$name
    (cd tree-$name && ~/buster-fast-bench/exclusive.sh timeout -k 5 1200 ./build.sh shifts --config Release ../lines-$name main_unit_executable.c 16 32 48) > lines-$name.log 2>&1 || { echo "shifts failed: $name" > chain9.status; exit 1; }
    for s in 16 32 48; do cp lines-$name/compiler-$s compiler-${name}e$s; done
    sha256sum compiler-${name}e16 compiler-${name}e32 compiler-${name}e48 > lines-$name.sha256
    for c in compiler-$name compiler-${name}e16 compiler-${name}e32 compiler-${name}e48 compiler-${name}s64; do
        echo "$c $(nm $c | grep -E ' [tT] (foreign_object_headers|foreign_fill_symbols|foreign_link_inputs|foreign_headers_vector)$' | tr '\n' ' ')"
    done >> lines.txt
done
list=
for s in '' e16 e32 e48 s64 s448 s1024 s2560; do list="$list fm$s fh5$s fh6$s"; done
./fhgate.sh g20-small inputs/small.args 1 7 $list > g20.log 2>&1
echo done > chain9.status
