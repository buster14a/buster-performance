#!/bin/bash
# Make the qualifier regression visible separately from the release object inventory.
set -euo pipefail
export LC_ALL=C
parent=$(realpath "$1")
candidate=$(realpath "$2")
src=$PWD/src/tests/compiler/gates_values.c
d=$(mktemp -d "${TMPDIR:-/tmp}/6506-qualifier.XXXXXX")
cd "$d"
trap 'echo "Failed case in $d" >&2' ERR
touch du_a.c du_b.c du_c.c
# Extract exactly the example compiled by the fixture.
cat >write.c <<'EOF'
#include <stdio.h>
#define wf_dr_write(ctx,file,body) fputs(body,stdout)
int main(void) {
EOF
sed -n '/^    wf_dr_write(fx, "dw_qualified.c",/,/^                "int dw_run.*);$/p' "$src" >>write.c
echo 'return ferror(stdout)!=0;}' >>write.c
clang -std=c17 -Wall -Werror write.c -o write
./write >dw_qualified.c
cat >dw_main.c <<'EOF'
#include <stdio.h>
int dw_run(int seed);
int main(void) { printf("%d %d\n",dw_run(1),dw_run(-4)); return 0; }
EOF
clang -std=c17 -w dw_qualified.c dw_main.c -o ref
test "$(./ref)" = '9 4'
printf 'driver\tlevel\ttile\tobject_sha256\tresult\n'
for who in parent candidate; do
    for level in cc opt; do
        mode=-O0
        if test "$level" = opt; then mode=-O2; fi
        for t in 0 16 256 511; do
            args=()
            if ((t));then args=(--tile-target "$t");fi
            name="$who-$level-$t"
            "${!who}/buster-$level" -std=c17 -w -c "$mode" "${args[@]}" dw_qualified.c -o "$name.o"
            clang -no-pie dw_main.c "$name.o" -o run
            ans=$(./run)
            if test "$name" = parent-cc-16; then
                test "$ans" = '5002 4997'
            else
                test "$ans" = '9 4'
                cmp "$name.o" "parent-$level-0.o"
            fi
            printf '%s\t%s\t%s\t%s\t%s\n' "$who" "$mode" "$t" "$(sha256sum "$name.o"|cut -d' ' -f1)" "$ans"
        done
    done
done
trap - ERR
cd /
rm -rf -- "$d"
