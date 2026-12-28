#!/bin/bash
# The trial that README.md describes: run.sh BUSTER LLVM LIBCLANG
#   BUSTER    a checkout of buster at afae25a2c, or a later one whose files the split still fits
#   LLVM      the pinned LLVM 23.1.4, with bin/clang
#   LIBCLANG  a directory with include/clang-c and lib/libclang.so.23.1 of the same version
# Everything is written into a new directory below TMPDIR, and stays there. It takes about 40 s on four CPUs.
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
export B=$(cd "$1" && pwd) L=$3 PATH="$2/bin:$PATH" CLANG="$2/bin/clang" W=$(mktemp -d)
export PYTHONDONTWRITEBYTECODE=1
echo "in $W"
python3 "$here/roles.py" "$B/src/buster/tools/ci/modules.c" "$W/roles.c"
clang -std=c17 -O2 -I"$L/include" "$W/roles.c" -o "$W/roles" -L"$L/lib" -l:libclang.so.23.1 -Wl,-rpath,"$L/lib"
mkdir "$W/b" && cp -r "$B/src" "$W/b/src" && (cd "$W/b" && python3 "$here/split.py" "$W")
mkdir "$W/c" && cp -r "$W/b/src" "$W/c/src" && (cd "$W/c" && python3 "$here/plant.py")

BUILDS="buster-ld ld-address ld-thread ld-memory unit-driver unit-link unit-executable unit-dynamic asan-driver asan-link asan-executable asan-dynamic benchmark"
MORE="buster-cc buster-opt buster-cxx dco cc-address cc-thread cc-memory cc-analyzer"
look() { cd "$1" && "$W/roles" --table "$W/$2.txt" raw "$4" 2> "$W/$3.$4.roles" > "$W/$3.$4.raw"; }
export -f look
{
    for p in $BUILDS; do echo "$B old old $p"; echo "$W/b new new $p"; echo "$W/c new planted $p"; done
    for p in $MORE; do echo "$B old old $p"; done
} | xargs -P "$(nproc)" -L1 bash -c 'look "$0" "$1" "$2" "$3"'
python3 "$here/account.py" "$W" "$BUILDS" new "$B" "$W/b" "$MORE"
python3 "$here/account.py" "$W" "$BUILDS" planted "$B" "$W/c"

# buster-ld's assembly, and build/compiler linked from its units. The flags are the Zen 5 version's (cmake/BusterSettings.cmake).
cat > "$W/start.ld" <<'LD'
SECTIONS
{
    .bss.buster_start (NOLOAD) : ALIGN(4096)
    {
        buster_start_data_begin = .;
        *(.bss.buster_start)
        buster_start_data_end = .;
    }
    ASSERT(SIZEOF(.bss.buster_start) <= 4096, "too big")
}
INSERT AFTER .bss;
LD
export FLAGS="-march=x86-64-v4 -maes -mgfni -mvaes -mavx512vbmi -mavx512vbmi2 -mavx512vpopcntdq -mavx512bitalg -mavx512vnni -mtune=znver5 -Isrc -fwrapv -funsigned-char -fno-strict-aliasing -Wall -Werror -fno-stack-protector -DBUSTER_HOST_SSP_DEFAULT=BUSTER_PREDEFINES_SSP_OFF -DBUSTER_CLANG_DEFAULT_TARGET=\"x\" -DBUSTER_EXECUTABLE_UNIT -DBUSTER_HOST_STATIC=1 -ffunction-sections"
object() {
    cd "$2"
    if [ "$1" = text ]; then
        clang $FLAGS -O3 -S -fno-verbose-asm -Wno-builtin-macro-redefined -D__LINE__=1 '-D__FILE__="file"' src/buster/app/ld.c -o "$W/$3.s"
    else
        clang $FLAGS -O1 -c "src/buster/$1" -o "$W/$3.$(basename "$1").o"
    fi
}
export -f object
UNITS="app/main.c app/main_unit_link.c app/main_unit_executable.c app/main_unit_dynamic.c tools/dev/lane_benchmark.c tools/dev/write_benchmark.c tools/dev/import_benchmark.c tools/dev/link_benchmark.c tools/dev/resolve_benchmark.c tools/dev/floors_benchmark.c"
{
    echo "text $B today"; echo "text $W/b split"
    for u in $UNITS; do echo "$u $B today"; echo "$u $W/b split"; done
} | xargs -P "$(nproc)" -L1 bash -c 'object "$0" "$1" "$2"'
for t in today split; do
    clang -static -fuse-ld=lld -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info -Wl,-T,"$W/start.ld" "$W/$t".*.c.o -o "$W/compiler.$t" -lm -ldl
    echo "$t: buster-ld's text $(grep -vE '^\s*\.(file|ident)' "$W/$t.s" | sha256sum | cut -c1-16), $(grep -vE '^\s*\.(file|ident)' "$W/$t.s" | wc -l) lines"
    echo "$t: build/compiler $(size -A "$W/compiler.$t" | awk '/^\.(tdata|tbss|init_array|fini_array|bss|bss\.buster_start) / { printf "%s %s  ", $1, $2 }')"
done
(cd "$B" && "$W/compiler.split" test-lanes > "$W/test-lanes.txt" 2>&1 && echo "split: compiler test-lanes passes")
