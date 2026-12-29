#!/bin/bash
# faults-candidate.sh BUSTER BASE HEAD: changes that candidate.sh has to notice, or may ignore, planted into a copy of the repository on top of
# BASE and HEAD, the timed pair. A CANDIDATE_CACHE that is set is used, so not beside another run. CASES, a regular expression, chooses some by their names. For each it prints which of the six builds' times still hold, beside what they should be.
set -uo pipefail
here=$(dirname "$(realpath "$0")") work=$(mktemp -d); trap 'rm -rf "$work"' EXIT
cd "$1"; base=$(git rev-parse "$2^{commit}") head=$(git rev-parse "$3^{commit}")
export CANDIDATE_CACHE=${CANDIDATE_CACHE:-$work/cache}; git clone -q -s --no-checkout . "$work/r"; cd "$work/r"; git config user.name a; git config user.email a@a; git config core.hooksPath /dev/null
on() { # REVISION EDIT: a commit on top of it
    git checkout -q -f --detach "$1"; eval "$2"; [ "$2" = true ] || ! git diff --quiet || echo "NOT PLANTED: $2" >&2; git add -A; git commit -q --allow-empty -m planted; git rev-parse HEAD
}
try() { # NAME, WHAT HOLDS, EDIT OF THE PARENT, EDIT OF THE CANDIDATE
    [[ "$1" =~ ${CASES:-.} ]] || return 0
    local p c; p=$(on "$base" "$3"); c=$(on "$head" "$4")
    "$here/candidate.sh" "$work/r" "$base" "$head" "$p" "$c" > "$work/out" 2>&1; local status=$?
    local holds; holds=$(sed -n 's/^\([a-z]*\): still holds.*/\1/p' "$work/out" | tr '\n' ' ')
    if [ "$holds" = "$2" ] && [ $status = $([ "$2" = "$all" ] && echo 0 || echo 1) ]; then echo "$1: right, what holds is: ${holds:-nothing}"; else echo "$1: WRONG (exit $status): holds '$holds', should be '$2'"; cat "$work/out"; fi
    grep -m1 "STALE" "$work/out" | cut -c1-260 | sed 's/^/    /'
}
all="release develop base arena import lower "
link=src/buster/linker/link.c
noinline="sed -i -E '/^[a-zA-Z].*\\blink_initialize_deferred\\(/s/^/__attribute__((noinline)) /' $link"
if [ "${4:-}" != quick ]; then
try "nothing but another commit" "$all" true true
try "a document changes on both sides" "$all" "echo >> README.md" "echo >> README.md"
fi
try "the same noinline on both sides, which only the parent's edit of arena.h optimizes again" "lower " "$noinline" "$noinline"
try "a function of the linker changes in the candidate alone" "lower " true "$noinline"
try "a comment behind the last line of the linker's file" "$all" "echo '// Nothing.' >> $link" "echo '// Nothing.' >> $link"
# The C compiler's own programs: a change that both sides share is no harm as long as both still make the same objects (since December 29).
engine=src/buster/compiler/engine.h
control="sed -i 's/^#define BUSTER_WF_MAX_CONTROL 512u/#define BUSTER_WF_MAX_CONTROL 640u/' $engine"
try "the C compiler's code changes on both sides" "$all" "$control" "$control"
try "the C compiler's code changes in the candidate alone" "arena import " true "$control"
try "the candidate's C compiler reads one more header, and its code stays" "arena import " true "sed -i 's/^#include <unistd.h>/&\n#include <wctype.h>/' $engine"
try "another flag for the C compiler on both sides" "arena import " "sed -i 's/^buster-cc compile -O3/buster-cc compile -O3 -fno-semantic-interposition/' src/buster/app/drivers.flags" "sed -i 's/^buster-cc compile -O3/buster-cc compile -O3 -fno-semantic-interposition/' src/buster/app/drivers.flags"
try "another --deal in the candidate" "lower " true "sed -i -E 's/--deal [0-9]+/--deal 91/' cmake/BusterCodegen.cmake"
try "another flag for the C compiler in the candidate" "arena import " true "sed -i 's/^buster-cc compile -O3/buster-cc compile -O3 -fno-semantic-interposition/' src/buster/app/drivers.flags"
try "another version of presplit, which only Develop uses, on both sides" "release lower " "sed -i 's/BUSTER_PRESPLIT_INERT_SHARE 4/BUSTER_PRESPLIT_INERT_SHARE 3/' src/buster/tools/codegen/presplit.c" "sed -i 's/BUSTER_PRESPLIT_INERT_SHARE 4/BUSTER_PRESPLIT_INERT_SHARE 3/' src/buster/tools/codegen/presplit.c"
