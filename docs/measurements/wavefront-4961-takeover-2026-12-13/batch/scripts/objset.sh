#!/usr/bin/env bash
# usage: objset.sh SET BINARY FLAG : compiles SET (lua or ctest) in one process with BINARY plain and with FLAG, each in
#   a fresh directory, and counts the objects that differ
set -uo pipefail
set_="$1"; b="$2"; flag="$3"
if [ "$set_" = lua ]; then
  FL=(-c -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX); mapfile -t FILES < <(ls "$HOME"/buster-fast-bench/wf-m1/corpora/lua-5.4.8/src/*.c | grep -v luac.c)
else
  FL=(-c -w); mapfile -t FILES < <(ls "$HOME"/buster-fast-bench/wf-c-testsuite/tests/single-exec/*.c)
fi
S=$(mktemp -d /dev/shm/wfos.XXXXXX); trap 'rm -rf "$S"' EXIT
mkdir -p "$S/a" "$S/b"
(cd "$S/a" && taskset -c 2 "$b" "${FL[@]}" "${FILES[@]}" 2> ../a.err)
(cd "$S/b" && taskset -c 2 "$b" "$flag" "${FL[@]}" "${FILES[@]}" 2> ../b.err)
n=0; t=0; for f in "$S"/a/*.o; do t=$((t+1)); cmp -s "$f" "$S/b/$(basename "$f")" || n=$((n+1)); done
echo "$set_: $n of $t objects differ ($(ls "$S"/b/*.o | wc -l) written with $flag; stderr $(wc -c < "$S/a.err")/$(wc -c < "$S/b.err"))"
