#!/bin/bash
# Count the driver's own token statistic at the end of each compile, including work on preambles.
# The appended source line also works on the unmodified parent with no probe header.
set -euo pipefail
export LC_ALL=C
here=$(cd "$(dirname "$0")" && pwd)
d=$(mktemp -d "${TMPDIR:-/tmp}/6506-tokens.XXXXXX")
for arm in "$@"; do
    src="$d/$arm"
    bash "$here/../prototypes/reconstruct.sh" "$arm" "$src" >"$d/$arm.chain"
    f="$src/src/buster/compiler/unit.c"
    test "$(grep -c '^    return built;$' "$f")" = 1
    sed -i '/^    return built;$/i\    fprintf(stderr, "WORK\\ttokens=%llu\\n", (unsigned long long)eng->stats.total_tokens);' "$f"
    COUNTERS=work bash "$here/run.sh" "tokens-$arm" "$src" >"$d/$arm.log" 2>&1 || { tail "$d/$arm.log" >&2;exit 1; }
done
cd "$WORK/offline"
printf 'unit\tarm\tinvocations\ttokens\n'
for u in raddbg_main radbin_main lnk sqlite3 shell lua33 ctest220 musl1336; do
    for a in "$@"; do
        awk -v u="$u" -v a="$a" '
            $1=="invocations"{n=$2}
            $1=="tokens"{t=$2}
            END{if (!n || !t) exit 1;printf "%s\t%s\t%d\t%d\n",u,a,n,t}
        ' "tokens-$a-$u.work"
    done
done
rm -rf -- "$d"
