#!/bin/bash
# one.sh COMPILER TAG FILE [FLAGS...]: one unit through the driver's default -c; prints
# "TAG<TAB>FILE<TAB>status<TAB>stderr-sha<TAB>object-sha|none<TAB>direct|full". The environment (BUSTER_DIRECT_IDS for
# check 1, BUSTER_DIRECT_PROBE_LOG for check 2) passes through. KEEP=DIR keeps each object as DIR/TAG/N.o, N the file's
# path with its slashes made underscores. From buster-performance direct-tobody-3592-2026-11-28/scripts/one.sh.
P=$1; tag=$2; f=$3; shift 3
mkdir -p "${EQTMP:-/home/user/work/eqtmp}"
t=$(mktemp -d "${EQTMP:-/home/user/work/eqtmp}/eq.XXXXXX")
err=$(cd "$t" && LLVM_PROFILE_FILE=/dev/null timeout 300 "$P" "$@" -c "$f" -o "$t/a.o" 2>&1 < /dev/null; echo "status=$?")
st=${err##*status=}
es=$(printf '%s' "${err%status=*}" | sha256sum | cut -c1-16)
if [ -f "$t/a.o" ]; then os=$(sha256sum < "$t/a.o" | cut -c1-16); readelf -p .comment "$t/a.o" 2>/dev/null | grep -q 'buster direct' && path=direct || path=full; else os=none; path=none; fi
if [ -n "${KEEP:-}" ] && [ -f "$t/a.o" ]; then mkdir -p "$KEEP/$tag"; cp "$t/a.o" "$KEEP/$tag/$(printf '%s' "$f" | tr '/' '_').o"; fi
printf '%s\t%s\t%s\t%s\t%s\t%s\n' "$tag" "$f" "$st" "$es" "$os" "$path"
rm -rf "$t"
