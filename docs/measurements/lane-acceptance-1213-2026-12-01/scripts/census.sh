#!/usr/bin/env bash
# census.sh OUT BUILD...: inside one hold, each build's musl, synth and Lua commands by 1 and 8 lanes once, its memory
# system calls counted by `strace -f -c` (the host's tracefs isn't readable, so perf has no tracepoints; strace's times
# are inflated and not used); the outputs' SHA-256 manifests and the diagnostics' digests to OUT.
set -u
D=$HOME/buster-fast-bench/1213-claude
out=$1; shift
unset CPATH C_INCLUDE_PATH
export SOURCE_DATE_EPOCH=1792454400 LC_ALL=C
corpus=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
musl=$corpus/libc/musl
mopts=(-std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 -I "$musl/arch/x86_64" -I "$musl/arch/generic"
    -I "$corpus/musl-generated/obj/src/internal" -I "$musl/src/include" -I "$musl/src/internal"
    -I "$corpus/musl-generated/obj/include" -I "$musl/include")
copts=(--predefines "$corpus/provenance/gnu17-pinned-predefines.txt" --target=x86_64-linux-gnu -march=znver5 -std=gnu17 -nostdinc
    -isystem "$corpus/headers/usr/lib/clang/23/include" -isystem "$corpus/headers/usr/local/include" -isystem "$corpus/headers/usr/include")
lopts=(-std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -w)
mapfile -t munits < $D/musl.txt
mapfile -t lunits < $D/lua.txt
sunits=($D/synth/*.c)
work=/dev/shm/1213-claude/census
mkdir -p "$out"
cpus_of() { case $1 in 1) echo 2 ;; 8) echo 0-7 ;; esac; }
for b in "$@"; do
    for lanes in 1 8; do
        for w in musl synth lua; do
            o=$work/$b-$w$lanes
            rm -rf "$o"; mkdir -p "$o"
            case $w in
                musl) args=(-c "${mopts[@]}" "${munits[@]}") ;;
                synth) args=(-c "${copts[@]}" "${sunits[@]}") ;;
                lua) args=("${lopts[@]}" -o lua "${lunits[@]}" -lm -ldl) ;;
            esac
            (cd "$o" && strace -f -c -U calls,errors,name -e trace=madvise,process_madvise,mmap,munmap,mprotect,pidfd_open -o "$out/syscalls-$b-$w$lanes.txt" -- taskset -c "$(cpus_of $lanes)" "$D/bin/$b" --lanes "$lanes" "${args[@]}" > "$o.stdout" 2> "$o.stderr")
            echo "$b $w$lanes status $?" >> "$out/status.txt"
            (cd "$o" && find . -type f | sort | xargs sha256sum) > "$out/manifest-$b-$w$lanes.txt"
            echo "$(sha256sum < "$o.stderr" | cut -c1-16) $(wc -c < "$o.stderr") $(sha256sum < "$o.stdout" | cut -c1-16)" > "$out/diagnostics-$b-$w$lanes.txt"
        done
    done
done
rm -rf "$work"
