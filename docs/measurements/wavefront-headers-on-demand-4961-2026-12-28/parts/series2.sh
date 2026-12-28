#!/usr/bin/env bash
# series2.sh FINAL: in /dev/shm/lowt, FINAL without its parts one after the other: tags q-PART are the trees after taking out that part and all before it
cd /dev/shm/lowt || exit 1; git checkout -q --detach $1; git tag -f q-final HEAD > /dev/null
for p in shelf10:6084f3f5 logic3:21977d66 seed2:046c045b weft2:673fdf83 press4:adb07603 flat1:345872e4 num2:d3385e99 stride2:e8c279af; do n=${p%:*}; c=${p#*:}
  if git revert -X theirs --no-edit $c > /dev/shm/rq.$n.log 2>&1; then git tag -f q-$n HEAD > /dev/null; echo "$n: $(git diff --shortstat HEAD HEAD~1 -- src/buster)"; else echo "$n FAILED $(git diff --name-only --diff-filter=U | tr '\n' ' ')"; git revert --abort; fi
done
