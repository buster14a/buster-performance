#!/bin/bash
# faults-candidate-linker.sh BUSTER PARENT CANDIDATE INPUTS WORK [CASE...]: whether candidate-linker.sh sees what it has to. In a clone of BUSTER it makes
# a comparison of CANDIDATE with PARENT, which stands for one that was timed, and then asks about it once for the same two commits and once for each
# planted fault. Each answer has to have the right exit status and to name the fault, and nothing else. WORK keeps the comparisons, about 60 MB each.
# Every case that changes a commit builds two linkers, which takes a minute or two. Exit status: 0 if every answer is right.
set -euo pipefail
script=$(dirname "$(realpath "$0")")/candidate-linker.sh inputs=$(realpath "$4"); mkdir -p "$5"; work=$(realpath "$5")
parent=$(git -C "$1" rev-parse "$2^{commit}") candidate=$(git -C "$1" rev-parse "$3^{commit}")
clone=$work/clone; rm -rf "$clone"
git clone -q -s --no-checkout "$(git -C "$1" rev-parse --path-format=absolute --git-common-dir)" "$clone"
git -C "$clone" config user.name faults; git -C "$clone" config user.email faults@localhost; git -C "$clone" config core.hooksPath /dev/null
shift 5; wanted=" ${*:-same shared-elsewhere shared parent candidate harness inputs linked line nothing older} "
# A comparison that was timed: its executables, and what a hold on the 9700X would have linked.
if [ ! -s "$work/timed/raw/inputs" ]; then
    mkdir -p "$work/first/raw" && echo 0123456789abcdef > "$work/first/raw/inputs"
    tree=$work/harness; rm -rf "$tree"; mkdir "$tree"; git -C "$clone" archive "$candidate" | tar -x -C "$tree"; (cd "$tree" && clang -O2 src/buster/tools/dev/bench.c -o "$work/wf_bench" -lm)
    (cd "$clone" && env -u BUSTER_LINKER_SPIN BUSTER_LINKER_ONLY=all BUSTER_LINKER_BASE="$parent" "$work/wf_bench" --linker build "$work/timed" "$inputs" "$candidate" > "$work/timed.log" 2>&1)
    mkdir "$work/timed/raw"; cp "$work/timed/manifest" "$work/first/"; cp "$work/timed/sources.sha256" "$work/first/"
    # Its first answer names the hash that the 9700X has now.
    "$script" "$clone" "$work/first" "$parent" "$candidate" "$inputs" "$work/now-same" > "$work/first.log" || true
    sed -n 's/.*was timed, and it would be \([0-9a-f]\{16\}\) now/\1/p' "$work/first.log" > "$work/timed/raw/inputs"; test -s "$work/timed/raw/inputs"
fi
# A commit on top of another one, in which `sed` has changed a file.
commit() { # ON FILE SED
    git -C "$clone" checkout -q -f --detach "$1" && sed -i "$3" "$clone/$2" && ! git -C "$clone" diff --quiet && git -C "$clone" commit -qam "a planted change of $2" && git -C "$clone" rev-parse HEAD
}
# CANDIDATE as it would be on another parent: its own change, on top of ON.
onto() { git -C "$clone" checkout -q -f --detach "$1" && git -C "$clone" cherry-pick "$parent..$2" > /dev/null && git -C "$clone" rev-parse HEAD; }
failed=0
ask() { # CASE STATUS TEXT... : what the answer has to say. Of the lines that say STALE there may be no other.
    local name=$1 status=$2 result=0 good=yes text; shift 2
    "$script" "$clone" "$timed" "$its_parent" "$its_candidate" "$its_inputs" "$now" > "$work/$name.log" 2>&1 || result=$?
    [ $result = "$status" ] || good=no
    for text in "$@"; do grep -qF -- "$text" "$work/$name.log" || good=no; done
    [ $status != 1 ] || [ "$(grep -c STALE "$work/$name.log")" = $# ] || good=no
    [ $status != 0 ] || ! grep -q STALE "$work/$name.log" || good=no
    echo "$name: exit $result, $([ $good = yes ] && echo right || echo WRONG): $(grep "STALE\|still hold\|candidate-linker:" "$work/$name.log" | cut -c1-170 | tr '\n' '|')"
    [ $good = yes ] || failed=1
}
case_() { [[ $wanted == *" $1 "* ]] || return 1; timed=$work/timed its_parent=$parent its_candidate=$candidate its_inputs=$inputs now=$work/now-$1; }
# A comparison that clang can't drop: 240 bytes are a whole number of every kind of entry. With 1 instead, as the build times' edit has it, the code stays the same.
importer=src/buster/linker/import.c narrower='0,/ && header->sh_size % entry_size == 0;/s// \&\& header->sh_size % entry_size == 0 \&\& header->sh_size != 240;/'
if case_ same; then ask same 0 "The linker's timings still hold."; fi
# Another change of main, which both sides have, in a program that isn't the linker.
if case_ shared-elsewhere; then its_parent=$(commit "$parent" src/buster/compiler/lower.c 's/return n->byte_off <= f->byte_off \&\& /return n->byte_off < f->byte_off \&\& /'); its_candidate=$(onto "$its_parent" "$candidate"); ask shared-elsewhere 0 "still hold"; fi
# The same in the linker: the difference between the two is what it was, and both are other programs.
if case_ shared; then its_parent=$(commit "$parent" $importer "$narrower"); its_candidate=$(onto "$its_parent" "$candidate"); ask shared 1 "The parent's buster-ld at four places: STALE" "The candidate's buster-ld at four places: STALE"; fi
if case_ parent; then # what the parent alone has: the candidate takes it back
    its_parent=$(commit "$parent" $importer "$narrower"); between=$(onto "$its_parent" "$candidate"); git -C "$clone" checkout -q -f "$candidate" -- $importer; git -C "$clone" commit -qam "taken back" --allow-empty
    its_candidate=$(git -C "$clone" rev-parse HEAD); test "$between" != "$its_candidate"; ask parent 1 "The parent's buster-ld at four places: STALE"; fi
if case_ candidate; then its_candidate=$(commit "$candidate" $importer "$narrower"); ask candidate 1 "The candidate's buster-ld at four places: STALE: head/p0/buster-ld head/p1/buster-ld head/p2/buster-ld head/p3/buster-ld"; fi
if case_ harness; then its_candidate=$(commit "$candidate" src/buster/tools/dev/bench_linker.c 's/^#define BUSTER_LINKER_WARM_NS UINT64_C(2000000)/#define BUSTER_LINKER_WARM_NS UINT64_C(3000000)/'); ask harness 1 "The harness: STALE: wf_bench"; fi
if case_ inputs; then # one byte of a file that is linked in the end
    its_inputs=$work/inputs; rm -rf "$its_inputs"; mkdir "$its_inputs"; cp -rL "$inputs/corpus" "$inputs/raddebugger" "$its_inputs/"; f=$(find "$its_inputs/corpus" -path '*sqlite/*' -name shell.c | head -n 1); chmod u+w "$f"; echo >> "$f"
    ask inputs 1 "The inputs' sources: STALE: sources.sha256"; rm -rf "$its_inputs"; fi
if case_ linked; then timed=$work/timed-linked now=$work/now-same; rm -rf "$timed"; cp -r "$work/timed" "$timed"; echo fedcba9876543210 > "$timed/raw/inputs"; ask linked 1 "What is linked on the 9700X: STALE: fedcba9876543210 was timed"; fi
if case_ line; then timed=$work/timed-line now=$work/now-same; rm -rf "$timed"; cp -r "$work/timed" "$timed"; sed -i '/head\/p2/d' "$timed/manifest"; ask line 2 "doesn't name wf_bench, the sources and eight executables"; fi
if case_ nothing; then timed=$work/timed-nothing now=$work/now-same; rm -rf "$timed"; cp -r "$work/timed" "$timed"; rm -r "$timed/raw"; ask nothing 2 "nothing was timed there"; fi
if case_ older; then its_parent=$candidate its_candidate=$parent; ask older 2 "doesn't contain"; fi
if [ $failed = 0 ]; then echo "Every answer is right."; else echo "Some answers are WRONG."; fi
exit $failed
