#!/usr/bin/env bash
# Stress radlink and radbin of a kept test-raddebugger directory under CPU load: their outputs' hashes per run.
# usage: stress.sh KEPT_DIRECTORY
set -u
D=${1:?usage: stress.sh KEPT_DIRECTORY}
W="$D/run"
spin()
{
    while :; do :; done
}
pids=()
for k in 1 2 3 4; do
    spin &
    pids+=("$!")
done
fresh()
{
    rm -rf -- "${D:?}/run"
    mkdir -- "$W"
}
link()
{
    fresh
    cp -R "$D"/inputs/radlink/. "$W"/
    (cd "$W" && HOME="$W" "$D"/clang/radlink /BREPRO /NODEFAULTLIB /ENTRY:mainCRTStartup /SUBSYSTEM:CONSOLE /DEBUG:FULL /RAD_DEBUG "$@" \
        /OUT:windows.exe w0.obj w1.obj w2.obj w3.obj w4.obj wmain.obj wsupport.obj > out.txt 2>&1)
    printf '%s %s\n' "$(sha256sum "$W/windows.pdb" | cut -c1-10)" "$(grep -v 'Work Dir\|Command Line' "$W/out.txt" | sha256sum | cut -c1-10)"
}
echo "radlink, default workers (PDB, output):"
for i in $(seq 1 20); do link; done | sort | uniq -c
echo "radlink /RAD_WORKERS:1 (PDB, output):"
for i in $(seq 1 20); do link /RAD_WORKERS:1; done | sort | uniq -c
echo "radbin --rdi raddbg, default threads:"
for i in $(seq 1 6); do
    fresh
    cp "$D"/inputs/rdi-raddbg/raddbg "$W"/
    (cd "$W" && HOME="$W" "$D"/clang/radbin --rdi raddbg --out:raddbg.rdi > out.txt 2>&1)
    printf '%s %s\n' "$(sha256sum "$W/raddbg.rdi" | cut -c1-10)" "$(sha256sum "$W/out.txt" | cut -c1-10)"
done | sort | uniq -c
kill "${pids[@]}"
wait 2> /dev/null
echo done
