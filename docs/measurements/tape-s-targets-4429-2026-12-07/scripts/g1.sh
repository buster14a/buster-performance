#!/bin/bash
# g1.sh BASE HEAD WORK LIST...: #4277's G1. Each LIST's lines (a name for the corpus's directory, then the compiler's
# arguments, with -o NAME) run by BASE and then by HEAD, the tape path's way (as listed) and the full pipeline's
# (--no-tape first, and any --tape left out), each way in WORK/NAME/WAY, the same path for both compilers (a -g text
# names its directory); each compiler's directories are then moved to WORK/NAME/COMPILER-WAY, and each way's texts and
# exit statuses compared between the compilers.
set -u
base=$1; head=$2; work=$3; shift 3
jobs=${JOBS:-4}
for compiler in base head; do
  bin=$base; [ $compiler = head ] && bin=$head
  for list in "$@"; do
    for way in tape full; do
      awk -v bin="$bin" -v work="$work" -v way="$way" 'BEGIN { FS = "\t" } {
          dir = work "/" $1 "/" way; out = ""
          args = (way == "full") ? " --no-tape" : ""
          for (i = 2; i <= NF; i += 1) { if (way == "full" && $i == "--tape") continue; args = args " " $i; if ($i == "-o") out = $(i + 1) }
          printf "mkdir -p %s && cd %s && %s%s > %s.out 2>&1; echo $? > %s.rc\n", dir, dir, bin, args, out, out
        }' "$list"
    done
  done > "$work/commands-$compiler"
  xargs -P "$jobs" -d '\n' -I{} bash -c '{}' < "$work/commands-$compiler"
  for d in "$work"/*/; do
    for way in tape full; do
      [ -d "$d/$way" ] && mv "$d/$way" "$d/$compiler-$way"
    done
  done
done
status=0
for d in "$work"/*/; do
  for way in tape full; do
    texts=$(ls "$d/base-$way"/*.s 2>/dev/null | wc -l)
    failed=$(grep -Lx 0 "$d/base-$way"/*.rc 2>/dev/null | wc -l)
    if diff -r -q -x '*.out' "$d/base-$way" "$d/head-$way" > "$d/diff-$way.txt"; then same=yes; else same=NO; status=1; fi
    echo "$(basename "$d") $way: texts $texts, nonzero exits $failed, identical $same"
  done
done
exit $status
