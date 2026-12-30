#!/bin/bash
# run.sh PROJECT WORK SOURCES INPUTS: preprocesses PROJECT's C files with clang and counts their asm statements into WORK/PROJECT.tsv.
#   PROJECT  musl, sqlite, zstd, mbedtls, ffmpeg or linux
#   SOURCES  where `apt-get source libzstd mbedtls ffmpeg linux` unpacked Ubuntu 24.04's packages
#   INPUTS   what `build/fetch-pinned wavefront INPUTS` of buster made: the frozen musl and SQLite
set -u
p=$1; w=$2; s=$3; i=$4; here=$(cd "$(dirname "$0")" && pwd)
mkdir -p "$w/$p"
clang -O2 -Wall -Wextra -Werror "$here/asm_census.c" -o "$w/asm_census-$p" || exit 1

# Preprocesses the files of LIST below DIR with the flags that follow.
each() {
  local dir=$1 list=$2; shift 2
  (cd "$dir" && xargs -a "$list" -P4 -I{} sh -c 'f=$1; o=$2; shift 2; clang -E -P -w "$@" "$f" -o "$o/$(echo "$f" | tr / _).i" 2>/dev/null || echo "FAIL $f"' sh {} "$w/$p" "$@")
}

# Runs the compile commands of `make -n V=1`, which NAME_RE matches, with -E in place of -c.
from_make() {
  python3 -I - "$1" "$w/$p" <<'PY' | tr '\n' '\0' | (cd "$2" && xargs -0 -P4 -n1 sh -c)
import re, shlex, sys
seen = set()
for line in open(sys.argv[1], errors='replace'):
    for m in re.finditer(r"(?:^|;)\s*(clang [^;]*? -c -o \S+ (\S+\.c))(?=\s|;|$)", line):
        if m.group(2) in seen or "'\\''" in m.group(1): continue
        try: words = shlex.split(m.group(1))
        except ValueError: continue
        seen.add(m.group(2))
        keep, k = ['clang', '-E', '-P', '-w'], 1
        while k < len(words) - 1:
            a = words[k]
            if a in ('-o', '-MF', '-MT'): k += 2; continue
            if not (a in ('-c', '-MMD', '-MP') or a.startswith('-W')): keep.append(a)
            k += 1
        keep += [m.group(2), '-o', sys.argv[2] + '/' + m.group(2).replace('/', '_') + '.i']
        print(' '.join(shlex.quote(x) for x in keep) + ' 2>/dev/null || echo FAIL ' + shlex.quote(m.group(2)))
PY
}

case $p in
  musl)
    m=$i/corpus/libc/musl; g=$i/corpus/musl-generated/obj
    # Of another machine's sources none, and of two with one name x86_64's.
    (cd "$m" && find src -name '*.c' | grep -v -E '/(aarch64|arm|i386|loongarch64|m68k|microblaze|mips|mips64|mipsn32|or1k|powerpc|powerpc64|riscv32|riscv64|s390x|sh|x32)/' | sort | while read -r f; do
      d=$(dirname "$f"); b=$(basename "$f" .c)
      if [ "$(basename "$d")" = x86_64 ] || ! { [ -e "$d/x86_64/$b.c" ] || [ -e "$d/x86_64/$b.s" ]; }; then echo "$f"; fi; done) > "$w/$p.src"
    each "$m" "$w/$p.src" -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 -I"$m/arch/x86_64" -I"$m/arch/generic" -I"$g/src/internal" -I"$m/src/include" -I"$m/src/internal" -I"$g/include" -I"$m/include";;
  sqlite)
    printf 'sqlite3.c\nshell.c\n' > "$w/$p.src"; each "$i/corpus/sqlite" "$w/$p.src" -I. -D_GNU_SOURCE;;
  zstd)
    d=$(echo "$s"/libzstd-*/lib); (cd $d && find . -name '*.c' | grep -v /legacy/ | sed 's,^\./,,' | sort) > "$w/$p.src"
    each "$d" "$w/$p.src" -I. -Icommon -DXXH_NAMESPACE=ZSTD_;;
  mbedtls)
    d=$(echo "$s"/mbedtls-*[0-9]); (cd $d && ls library/*.c) > "$w/$p.src"
    each "$d" "$w/$p.src" -Iinclude -Ilibrary -D_POSIX_C_SOURCE=200112L -O2;;
  ffmpeg)
    d=$(echo "$s"/ffmpeg-*[0-9])
    [ -e "$d/config.h" ] || (cd $d && ./configure --cc=clang --disable-x86asm --disable-doc --disable-programs --disable-autodetect --disable-stripping > "$w/$p.config" 2>&1)
    (cd $d && make -n V=1 > "$w/$p.make" 2>/dev/null); from_make "$w/$p.make" "$d";;
  linux)
    d=$(echo "$s"/linux-*[0-9])
    (cd $d && make LLVM=1 defconfig && make LLVM=1 -j4 prepare modules_prepare) > "$w/$p.config" 2>&1
    (cd $d && make LLVM=1 -n V=1 all > "$w/$p.make" 2>/dev/null); from_make "$w/$p.make" "$d";;
esac
find "$w/$p" -name '*.i' | LC_ALL=C sort > "$w/$p.list"
"$w/asm_census-$p" "$p" < "$w/$p.list" > "$w/$p.tsv"
echo "$p: $(wc -l < "$w/$p.list") files, $(awk -F'\t' '$2=="total"&&$3=="statements"{print $4 " statements, " $5 " different"}' "$w/$p.tsv")"
