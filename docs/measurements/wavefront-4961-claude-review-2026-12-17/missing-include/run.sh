#!/bin/sh
# An #include whose header does not exist, compiled by buster-wf-cc and by clang, and a Ninja build in
# which a compile does not wait for the rule that generates its header (buster#5316).
# Usage: WF=/path/to/buster-wf-cc [CLANG=clang] sh run.sh   (needs ninja for the last part)
set -u
WF=${WF:?set WF to buster-wf-cc}
CLANG=${CLANG:-clang}
T=$(mktemp -d)
cd "$T" || exit 1
printf '#include <nonexistent_xyz.h>\nint marker;\n' > angled.c
printf '#include "nonexistent_q.h"\nint marker;\n' > quoted.c
printf '#include "config.h"\n#ifdef HAVE_FAST_PATH\nint fast_path;\n#else\nint slow_path;\n#endif\n' > uses_config.c
# What autoconf's AC_CHECK_HEADER compiles: the header exists if this compiles.
printf '#include <nonexistent_xyz.h>\nint main(void) { return 0; }\n' > conftest.c
# __has_include must keep answering 0 for a missing header.
printf '#if __has_include(<nonexistent_xyz.h>)\nint yes;\n#else\nint no;\n#endif\n' > has_include.c
for f in angled quoted uses_config conftest has_include; do
    for cc in "$WF" "$CLANG"; do
        tag=$(basename "$cc")
        rm -f out.o
        "$cc" -c $f.c -o out.o 2>err.txt
        rc=$?
        syms=$( [ -f out.o ] && nm out.o | awk '{print $3}' | tr '\n' ' ')
        printf '%-12s %-13s exit %s  symbols: %-18s stderr: %s\n' "$f" "$tag" "$rc" "$syms" "$(head -1 err.txt)"
    done
done
for cc in "$WF" "$CLANG"; do
    tag=$(basename "$cc")
    d="$T/ninja.$tag"
    mkdir "$d"
    cp uses_config.c "$d/"
    cat > "$d/build.ninja" <<NINJA
rule gen
  command = sleep 0.3 && echo '#define HAVE_FAST_PATH 1' > \$out
rule cc
  command = $cc -c \$in -o \$out
build config.h: gen
build uses_config.o: cc uses_config.c
default uses_config.o config.h
NINJA
    (cd "$d" && ninja -j2 >log1.txt 2>&1; echo $? > rc1.txt)
    first=$( [ -f "$d/uses_config.o" ] && nm "$d/uses_config.o" | awk '{print $3}')
    (cd "$d" && ninja -j2 >log2.txt 2>&1; echo $? > rc2.txt)
    second=$( [ -f "$d/uses_config.o" ] && nm "$d/uses_config.o" | awk '{print $3}')
    printf 'ninja %-13s first build exit %s, object [%s]; second build exit %s (%s), object [%s]\n' "$tag" "$(cat "$d/rc1.txt")" "$first" "$(cat "$d/rc2.txt")" "$(tail -1 "$d/log2.txt")" "$second"
done
echo "buster-wf-cc sha256 $(sha256sum "$WF" | cut -d' ' -f1)"
echo "clang: $("$CLANG" --version | head -1)"
echo "ninja $(ninja --version)"
rm -rf "$T"
