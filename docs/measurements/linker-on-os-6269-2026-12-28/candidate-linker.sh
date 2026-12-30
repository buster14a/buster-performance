#!/bin/bash
# candidate-linker.sh BUSTER TIMED PARENT CANDIDATE INPUTS NOW: whether the timings in TIMED, a directory of `wf_bench --linker`, still hold for CANDIDATE
# against PARENT, the main that it would be merged into.
#
# They hold only for the same programs and the same inputs. So the candidate's own harness makes a comparison of the two anew in the directory NOW, as it
# would for a real one, and all of these have to be the same, by their hashes:
#   - the eight executables that are timed: buster-ld of both revisions, each at four places;
#   - wf_bench itself;
#   - the sources of the inputs, with the commands that make them;
#   - what was linked, TIMED's raw/inputs. The 9700X is asked for the hash that a hold would write there now. A few files are read for that. Nothing is
#     built, linked or timed there, and nothing is written but in a directory of its own.
# The revisions that TIMED names don't matter. PATH's clang builds, and it has to be the one that built TIMED, or nothing is the same.
# INPUTS is what `fetch-pinned wavefront INPUTS` lays out. NOW is new, empty or an earlier one's, which is used again if it is of the same two commits.
# buster-ldc isn't timed: `same-code --strict` and the 30 files of `wf_bench --linker outputs` are there for it.
# Exit status: 0 the timings still hold, 1 they are stale, 2 it can't say.
set -euo pipefail
fail() { echo "candidate-linker: $*" >&2; exit 2; }
set -E; trap 'fail "line $LINENO failed"' ERR
[ $# = 6 ] || fail "usage: candidate-linker.sh BUSTER TIMED PARENT CANDIDATE INPUTS NOW"
timed=$(realpath "$2") inputs=$(realpath "$5") now=$(realpath -m "$6")
cd "$1"
parent=$(git rev-parse --verify --quiet "$3^{commit}") || fail "no commit $3"
candidate=$(git rev-parse --verify --quiet "$4^{commit}") || fail "no commit $4"
[ "$(git merge-base "$parent" "$candidate")" = "$parent" ] || fail "$candidate doesn't contain $parent"
command -v clang > /dev/null || fail "no clang on PATH"
work=$(mktemp -d "${TMPDIR:-/tmp}/candidate-linker-XXXXXX"); trap 'rm -rf "$work"' EXIT
# A manifest's hashes, `NAME HASH` in the order of the names. Every one that a comparison has must be there, once, and nothing else.
{ echo wf_bench; echo sources.sha256; for side in base head; do for place in 0 1 2 3; do echo "$side/p$place/buster-ld"; done; done; } | LC_ALL=C sort > "$work/names"
hashes() {
    [ -s "$1/manifest" ] || fail "$1 has no manifest"
    tail -n +2 "$1/manifest" | sed -nE 's/^([0-9a-f]{64})  (.*)$/\2 \1/p' | LC_ALL=C sort > "$2"
    [ "$(wc -l < "$2")" = "$(($(wc -l < "$1/manifest") - 1))" ] && cut -d' ' -f1 "$2" | cmp -s - "$work/names" || fail "the manifest of $1 doesn't name wf_bench, the sources and eight executables, each once"
}
hashes "$timed" "$work/timed"
only=$(head -n 1 "$timed/manifest" | cut -d' ' -f1)
[ -e "$timed/raw" ] && raw=$timed/raw || raw=$timed/results/raw # where `report` puts it
linked=$(cat "$raw/inputs" 2> /dev/null) || fail "$timed doesn't say what was linked: nothing was timed there"
[[ $linked =~ ^[0-9a-f]{16}$ ]] || fail "$timed has '$linked' as the hash of what was linked"
# The candidate's harness, compiled as docs/commands/linker-comparison.md says, since its hash counts.
mkdir "$work/harness" && git archive "$candidate" | tar -x -C "$work/harness"
(cd "$work/harness" && clang -O2 src/buster/tools/dev/bench.c -o "$work/wf_bench" -lm) || fail "the harness of $candidate doesn't compile"
if ! { [ -s "$now/manifest" ] && [ "$(head -n 1 "$now/manifest")" = "$only $parent $candidate" ] && [ -s "$now/of" ] && [ "$(cat "$now/of")" = "$inputs" ] && cmp -s "$work/wf_bench" "$now/wf_bench"; }; then
    env -u BUSTER_LINKER_SPIN BUSTER_LINKER_ONLY="$only" BUSTER_LINKER_BASE="$parent" "$work/wf_bench" --linker build "$now" "$inputs" "$candidate" > "$work/build.log" 2>&1 || { tail -n 5 "$work/build.log" >&2; fail "the comparison can't be built"; }
    echo "$inputs" > "$now/of"
fi
hashes "$now" "$work/now"
echo "Timed: $(head -n 1 "$timed/manifest" | awk '{ print substr($2, 1, 9) " and " substr($3, 1, 9) }'). Now: ${parent:0:9} and ${candidate:0:9}."
stale=0
judge() { # WHAT NAME...: whether the files are the same in both
    local what=$1 name differ=; shift
    for name in "$@"; do [ "$(grep "^$name " "$work/timed")" = "$(grep "^$name " "$work/now")" ] || differ="$differ $name"; done
    if [ -z "$differ" ]; then echo "$what: the same"; else echo "$what: STALE:$differ"; stale=1; fi
}
judge "The parent's buster-ld at four places" base/p{0..3}/buster-ld
judge "The candidate's buster-ld at four places" head/p{0..3}/buster-ld
judge "The harness" wf_bench
judge "The inputs' sources" sources.sha256
if ! cmp -s "$timed/sources.sha256" "$now/sources.sha256"; then { diff "$timed/sources.sha256" "$now/sources.sha256" || true; } | sed -n 's/^> [0-9a-f]*  /  another /p' | head -n 3; fi
# The inputs' directory there is shared with the holds of other comparisons, which write into it while they hash. So the hash is made of a copy of the few
# files that it needs, by the harness's own function.
cat > "$work/identity.c" <<'C'
#define main bench_main
#include "src/buster/tools/dev/bench.c"
#undef main
int main(int count, char** arguments)
{
    const char* linked = "";
    if (count == 2)
    {
        const LinkerSettings settings = linker_settings(arguments[1]);
        const char* const here = wfb_corpora_ask(wfb_text("cd '%s' && pwd -P", arguments[1]));
        const char* const inputs = linker_inputs_directory(here);
        const char* const own = wfb_text("%s/inputs", here);
        bool good = true;
        for (size_t i = 0u; good && i < BUSTER_LINKER_INPUTS; i += 1u)
        {
            const LinkerInput* const input = &linker_inputs[i];
            good = !linker_input_wanted(&settings, input->name) ||
                   wfs_shell("mkdir -p '%s/%s' && cp '%s/%s/complete' '%s/%s/' && cp '%s/%s.line' '%s/'", own, input->directory, inputs, input->directory, own, input->directory, inputs, input->name, own) == 0;
        }
        linked = good ? linker_identity(own, &settings) : "";
    }
    puts(linked);
    return strlen(linked) == 16u ? 0 : 2;
}
C
if grep -q '^sources.sha256 ' <(comm -12 "$work/timed" "$work/now"); then
    (cd "$work/harness" && clang -O1 -w -I. -o "$work/identity" "$work/identity.c" -lm) || fail "the question to the 9700X doesn't compile"
    cp "$now/manifest" "$now/sources.sha256" "$work/" && tar -C "$work" -cf "$work/ask.tar" identity manifest sources.sha256
    there=$(tailscale ssh "${BUSTER_SWEEP_HOST:-david@benchpress}" 'd=$(mktemp -d) && cd "$d" && tar -xf - && ./identity . 2> error || tail -n 2 error >&2; cd / && rm -rf "$d"' < "$work/ask.tar" 2> "$work/there" || true)
    [[ $there =~ ^[0-9a-f]{16}$ ]] || fail "the 9700X can't say what it would link: $(tail -n 2 "$work/there" | tr '\n' ' ')"
    if [ "$there" = "$linked" ]; then echo "What is linked on the 9700X: the same ($there)"; else echo "What is linked on the 9700X: STALE: $linked was timed, and it would be $there now"; stale=1; fi
fi
if [ $stale = 0 ]; then echo "The linker's timings still hold."; else echo "The linker has to be timed again."; fi
exit $stale
