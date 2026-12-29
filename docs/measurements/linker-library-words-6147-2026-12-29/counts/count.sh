#!/bin/bash
# Counts of the user's instructions for each link, on one lane: the comparison's pair (old) and the merged pair (new).
# count.sh INPUTS, from the directory with the four linkers. Prints: input linker instructions, the lowest of three runs.
here=$PWD; inputs=$1; out=$(mktemp -d /dev/shm/claude-6147-counts.XXXXXX); trap 'rm -rf "$out"' EXIT
cd "$inputs" || exit 1
for i in hello_pie hello_static sqlite_o sqlite_g raddbg synth_o synth_g buster_self synthcpp_o synthcpp_g; do
    line=$(ls "$i.line" "$i.link" "lines/$i" 2>/dev/null | head -1)
    [ -n "$line" ] || { echo "$i: no link line"; exit 1; }
    for l in old-base old-head new-base new-head; do
        mapfile -t a < <(sed "s|@OUT@|$out/a|" "$line")
        best=
        for r in 1 2 3; do
            perf stat -x, -e instructions:u -o "$out/p" "$here/$l" --lanes=1 "${a[@]}" >/dev/null 2>"$out/e" || { echo "$i $l failed: $(head -c 300 "$out/e")"; exit 1; }
            n=$(grep instructions "$out/p" | cut -d, -f1)
            [ -z "$best" ] || [ "$n" -lt "$best" ] && best=$n
        done
        echo "$i $l $best"
    done
done
