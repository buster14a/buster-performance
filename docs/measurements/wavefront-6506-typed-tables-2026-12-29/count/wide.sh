#!/bin/bash
# Count both stages on generated tables, after count/run.sh built these drivers.
set -euo pipefail
export LC_ALL=C
here=$(cd "$(dirname "$0")" && pwd)
D=$(realpath "${WORK:?set WORK}/offline")
export D
work=$(mktemp -d "${TMPDIR:-/tmp}/wide-6506.XXXXXX")
cd "$work"
touch a.c b.c c.c
suite=${SUITE:-wide}
case $suite in wide|matrix|queue) ;; *) exit 2 ;; esac
trap 'printf "Failed case in %s\n" "$work" >&2' ERR
clang -std=c17 -Wall -Wextra -Werror -O2 "$here/../checks/generate-$suite.c" -o emit
clang -std=c17 -Wall -Wextra -Werror -O2 "$here/../checks/main.c" -c -o main.o
printf 'seed\trows\tarm\twhole\tfile_scope\tsha256\n'
for i in ${SEEDS:-0 1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 16 32 48 64 80}; do
    n=$suite$i
    ./emit "$i" "${ROWS:-1024}" >unit.c
    clang -std=c17 -w -c unit.c -o clang.o
    clang -no-pie main.o clang.o -o ref
    ./ref >reference
    for a in parent "$@"; do
        totals=""
        for arm in "$a" "fs-$a"; do
            BLOCKS_OUT="$D/$arm-$n.bin" "$D/$arm" -w -std=c17 -O0 -c unit.c -o new.o
            if [[ "$arm" == parent ]];then
                cp new.o base.o
                clang -no-pie main.o base.o -o run
                ./run >actual
                cmp reference actual
            fi
            cmp base.o new.o
            bash "$here/summarize.sh" "$arm" "$n" >/dev/null
            totals+="$(awk '$1=="TOTAL"{print $2}' "$D/$arm-$n.hist")"$'\t'
        done
        printf '%d\t%d\t%s\t%s%s\n' "$i" "${ROWS:-1024}" "$a" "$totals" "$(sha256sum new.o |cut -d' ' -f1)"
    done
done
trap - ERR
cd /
rm -rf -- "$work"
