#!/bin/bash
# run.sh COMPILER CORPUS INPUTS BUSTER OUT [BASE]: every unit of the spine's census (buster#3703) through COMPILER's
# default -c, a census build (patches/c_direct-census.diff) that writes each direct attempt's events to
# OUT/events/TAG/N.ev; then OUT/manifest.tsv (TAG, unit, events) for census.c, and OUT/objects.tsv (each unit's status,
# its object's hash and the path that wrote it, by `.comment`). With BASE, an unpatched compiler of the same commit,
# OUT/objects-base.tsv too: the census build must give every unit the same status, object and path. Last, census/census
# (CENSUS names another) reads the events into OUT's summary.txt, units.tsv, cases.txt and stretches.tsv.
#
# CORPUS is tools/ci/fetch-corpus.sh's frozen corpus; INPUTS holds lua-5.4.8 and c-testsuite (their pinned archive and
# commit, as the 9700X job fetches them); BUSTER the checkout whose tests/ and src/ are the compiler's own units.
set -uo pipefail
P=$(realpath "$1"); C=$(realpath "$2"); I=$(realpath "$3"); B=$(realpath "$4"); out=$(realpath -m "$5")
base=${6:+$(realpath "$6")}
here=$(cd "$(dirname "$0")" && pwd)
census=${CENSUS:-$here/../census/census}
jobs=${CENSUS_JOBS:-$(nproc)}
export OUT=$out
mkdir -p "$out/events"
M=$C/libc/musl
headers=(--predefines "$C/provenance/gnu17-pinned-predefines.txt" --target=x86_64-linux-gnu -march=znver5 -nostdinc
         -isystem "$C/headers/usr/lib/clang/23/include" -isystem "$C/headers/usr/local/include" -isystem "$C/headers/usr/include")
musl=(-nostdinc -ffreestanding -D_XOPEN_SOURCE=700 -I "$M/arch/x86_64" -I "$M/arch/generic" -I "$C/musl-generated/obj/src/internal"
      -I "$M/src/include" -I "$M/src/internal" -I "$C/musl-generated/obj/include" -I "$M/include")

# A line a unit: TAG, FILE, then its flags, tab-separated.
list=$out/units.list
{
    printf 'sqlite\t%s\t%s\n' "$C/sqlite/sqlite3.c" "$(printf '%s\t' "${headers[@]}" -std=gnu17 -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE "-I$C/sqlite")"
    printf 'sqlite-shell\t%s\t%s\n' "$C/sqlite/shell.c" "$(printf '%s\t' "${headers[@]}" -std=gnu17 "-I$C/sqlite")"
    for f in "$I"/lua-5.4.8/src/*.c; do
        printf 'lua\t%s\t%s\n' "$f" "$(printf '%s\t' "${headers[@]}" -std=gnu99 -O2 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX)"
    done
    for f in "$M"/src/*/*.c "$M"/src/*/x86_64/*.c; do
        printf 'musl\t%s\t%s\n' "$f" "$(printf '%s\t' -std=c99 "${musl[@]}")"
        printf 'musl-gnu99\t%s\t%s\n' "$f" "$(printf '%s\t' -std=gnu99 "${musl[@]}")"
    done
    for f in "$I"/c-testsuite/tests/single-exec/*.c; do
        printf 'c-testsuite\t%s\t%s\n' "$f" "$(printf '%s\t' "${headers[@]}" -std=gnu17)"
    done
    (cd "$B" && git ls-files 'tests/*.c' 'tests/**/*.c') | while read -r f; do
        printf 'tests\t%s\t%s\n' "$B/$f" "$(printf '%s\t' "${headers[@]}" -std=gnu17)"
    done
    (cd "$B" && git ls-files 'src/*.c' 'src/**/*.c' 'tools/*.c' 'tools/**/*.c') | while read -r f; do
        printf 'self\t%s\t%s\n' "$B/$f" "$(printf '%s\t' "${headers[@]}" -std=gnu17 "-I$B/src" -fwrapv -funsigned-char -fno-strict-aliasing)"
    done
} > "$list"
awk -F'\t' '{ n[$1] += 1; printf "%s\t%s\t%s/events/%s/%d.ev\n", $1, $2, ENVIRON["OUT"], $1, n[$1] }' OUT="$out" "$list" > "$out/manifest.tsv"
cut -f1 "$list" | sort -u | while read -r t; do mkdir -p "$out/events/$t"; done

# One unit: COMPILER EVENTS TAG FILE FLAGS... -> TAG FILE status object-hash path
one()
{
    local compiler=$1 events=$2 tag=$3 file=$4
    shift 4
    local t
    t=$(mktemp -d /dev/shm/census.XXXXXX)
    local status=0
    (cd "$t" && BUSTER_DIRECT_CENSUS=$events timeout 300 "$compiler" "$@" -c "$file" -o "$t/a.o" > "$t/err" 2>&1 < /dev/null) || status=$?
    local hash=none path=none
    if [ -f "$t/a.o" ]; then
        hash=$(sha256sum < "$t/a.o" | cut -c1-16)
        if readelf -p .comment "$t/a.o" 2> /dev/null | grep -q 'buster direct'; then path=direct; else path=full; fi
    fi
    printf '%s\t%s\t%s\t%s\t%s\n' "$tag" "$file" "$status" "$hash" "$path"
    rm -rf "$t"
}
export -f one

paste "$list" "$out/manifest.tsv" | awk -F'\t' -v P="$P" '{
    n = NF; events = $n; printf "%s\t%s\t%s\t%s", P, events, $1, $2
    for (i = 3; i <= n - 3; i += 1) if ($i != "") printf "\t%s", $i
    printf "\n" }' > "$out/commands.tsv"
tr '\t' '\0' < /dev/null > /dev/null
while IFS= read -r line; do printf '%s\0' "$line"; done < "$out/commands.tsv" |
    xargs -0 -P "$jobs" -I{} bash -c 'IFS=$'"'"'\t'"'"' read -r -a a <<< "$1"; one "${a[@]}"' _ {} | sort > "$out/objects.tsv"

if [ -n "$base" ]; then
    awk -F'\t' -v P="$base" 'BEGIN { OFS = "\t" } { $1 = P; $2 = "/dev/null"; print }' "$out/commands.tsv" > "$out/commands-base.tsv"
    while IFS= read -r line; do printf '%s\0' "$line"; done < "$out/commands-base.tsv" |
        xargs -0 -P "$jobs" -I{} bash -c 'IFS=$'"'"'\t'"'"' read -r -a a <<< "$1"; BUSTER_DIRECT_CENSUS= one "${a[@]}"' _ {} | sort > "$out/objects-base.tsv"
    if cmp -s "$out/objects.tsv" "$out/objects-base.tsv"; then
        echo "SAME: the census build and the base give every unit the same status, object and path ($(wc -l < "$out/objects.tsv") units)"
    else
        echo "DIFFERENT:"; diff "$out/objects-base.tsv" "$out/objects.tsv" | head -40
    fi
fi
awk -F'\t' '{ n[$1 " " $5] += 1 } END { for (k in n) print k, n[k] }' "$out/objects.tsv" | sort
"$census" "$out/manifest.tsv" "$out"
