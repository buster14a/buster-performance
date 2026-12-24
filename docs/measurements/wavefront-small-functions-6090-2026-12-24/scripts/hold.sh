#!/bin/bash
# hold.sh KIND NAME PAD ROUNDS ARM...: the runs of one hold of the 9700X's lock (call it through exclusive.sh), on CPU 2.
#   compile CORPUS PAD ROUNDS ARM...: bin/ARM-pPAD ${OPT:--O2} compiles CORPUS; an arm X=Y is a second copy of bin/Y-pPAD
#   mem CORPUS PAD ROUNDS ARM...: the same runs, peak memory in KiB
#   run PROGRAM PAD ROUNDS ARM...: runs prog/ARM.PROGRAM.PAD
# Each arm's executable is a fresh file. The arms are rotated, and every second round goes backwards.
export LC_ALL=C; D=$(cd "$(dirname "$0")" && pwd); kind=$1; name=$2; pad=$3; rounds=$4; shift 4; arms=("$@"); A=$#
W=/dev/shm/6090s; mkdir -p "$W" "$D/out"; o=$D/out/$kind$OPT.$name.${arms[0]}.p$pad.txt
sqlite=/var/lib/buster-9700x/corpora/preprocessor-391e729af658/sqlite
EV=cycles:u,cycles:k,instructions:u,instructions:k,branch-misses:u
rad=(-c -w -mcx16 -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 '-DBUILD_GIT_HASH="5b0d5f6"'
     -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103 -nostdinc -I../src -I../local -I../../system/freetype2 -I../../system/libpng16
     -isystem ../../clang -isystem ../../system/x86_64-linux-gnu -isystem ../../system)
{ echo "# $kind $name $pad $rounds ${arms[0]} $(date -u +%FT%TZ) load $(cut -d' ' -f1-3 /proc/loadavg) $(uname -r)"; ps -eo psr,pcpu,etimes,comm --sort=-pcpu | sed -n 2,4p | sed 's/^/# /'; } >> "$o"
for a in "${arms[@]}"; do
    if [ $kind = run ]; then src=$D/prog/${a#*=}.$name.$pad; else src=$D/bin/${a#*=}-p$pad; fi
    cp "$src" "$W/${a%%=*}" && chmod +x "$W/${a%%=*}" && echo "# ${a%%=*} $(sha256sum < "$src" | cut -c1-16)" >> "$o" || { echo "# FAIL no $src" >> "$o"; exit 1; }
done
one() { # ARM ROUND COMMAND...: arm, round, exit status, the counts, and a hash of the output that has no times
    local a=$1 r=$2 s; shift 2
    if [ $kind = mem ]; then
        python3 -I -c 'import os,sys
p=os.posix_spawn(sys.argv[1],sys.argv[1:],os.environ)
_,s,u=os.wait4(p,0)
print(sys.argv[0] if 0 else "", os.waitstatus_to_exitcode(s), u.ru_maxrss)' "$@" > "$W/st" 2> "$W/out"; echo "$a $r$(cat "$W/st")" >> "$o"
    else
        perf stat -x, -e $EV -o "$W/st" taskset -c 2 "$@" > "$W/out" 2>&1; s=$?
        echo "$a $r $s $(grep -E 'cycles|instr|branch' "$W/st" | cut -d, -f1 | tr '\n' ' ')$(grep -v 'TOTAL\|\.[0-9][0-9][0-9]s$' "$W/out" | md5sum | cut -c1-8)" >> "$o"
    fi
}
for ((r = 0; r <= rounds; r += 1)); do
    for ((i = 0; i < A; i += 1)); do
        a=${arms[$(( ((r % 2 ? A - 1 - i : i) + r) % A ))]}; a=${a%%=*}
        case $kind.$name in
            run.st) (cd "$W" && one "$a" $r "$W/$a" --size 25 --verify --testset main);;
            run.lua) for s in arithmetic calls closures strings tables; do (cd "$D/lua" && one "$s:$a" $r "$W/$a" $s.lua); done;;
            run.link) rm -f "$W"/out.*; (cd "$D/coff" && one "$a" $r "$W/$a" /BREPRO /NODEFAULTLIB /ENTRY:mainCRTStartup /SUBSYSTEM:CONSOLE /DEBUG:FULL /RAD_DEBUG /RAD_WORKERS:1 "/OUT:$W/out.exe" "/PDB:$W/out.pdb" @objs.rsp); sha256sum "$W"/out.exe "$W"/out.pdb | cut -c1-12 | tr "\n" " " | sed "s/^/# files $a /" >> "$o"; echo >> "$o";;
            run.sort) for s in "u64 60" "rec24 40"; do set -- $s; one "$1:$a" $r "$W/$a" $s; done;;
            run.six) one "$a" $r "$W/$a";;
            run.rad) rm -f "$W/x.rdi"; one "$a" $r "$W/$a" --rdi "$D/radbin_c0g" --out:"$W/x.rdi" --thread_count:1;;
            run.loops) for s in mix16 mix16_written count16 count16_written find32 sum32; do one "$s:$a" $r "$W/$a" $s 100000; done;;
            *.sqlite3) one "$a" $r "$W/$a" ${OPT:--O2} -w -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION "-I$sqlite" "$sqlite/sqlite3.c" -o "$W/x.o";;
            *.lua) mkdir -p "$W/l"; (cd "$W/l" && one "$a" $r "$W/$a" ${OPT:--O2} -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c $(ls "$D"/inputs/lua/*.c | grep -v '/luac\.c$'));;
            *.raddbg) (cd "$D/inputs/raddebugger/build" && one "$a" $r "$W/$a" ${OPT:--O2} "${rad[@]}" ../src/raddbg/raddbg_main.c -o "$W/x.o");;
            *.radbin) (cd "$D/inputs/raddebugger/build" && one "$a" $r "$W/$a" ${OPT:--O2} "${rad[@]}" ../src/radbin/radbin_main.c -o "$W/x.o");;
            *.lnk) (cd "$D/inputs/raddebugger/build" && one "$a" $r "$W/$a" ${OPT:--O2} "${rad[@]}" ../src/linker/lnk.c -o "$W/x.o");;
            *.metagen) (cd "$D/inputs/raddebugger/build" && one "$a" $r "$W/$a" ${OPT:--O2} "${rad[@]}" ../src/metagen/metagen_main.c -o "$W/x.o");;
            *.server) (cd "$D/inputs/raddebugger/build" && one "$a" $r "$W/$a" ${OPT:--O2} "${rad[@]}" ../src/raddbg_server/raddbg_server_main.c -o "$W/x.o");;
            *) echo "# FAIL unknown $kind $name" >> "$o";;
        esac
    done
done
echo "# end $(date -u +%FT%TZ) load $(cut -d' ' -f1-3 /proc/loadavg)" >> "$o"; rm -rf /dev/shm/6090s
