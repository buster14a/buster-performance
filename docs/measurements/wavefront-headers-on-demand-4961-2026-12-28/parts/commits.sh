#!/usr/bin/env bash
# commits.sh SERIES.json MSGS: the series as commits on origin/main in /dev/shm/lowt, detached; ends with the tag clean-4961
cd /dev/shm/lowt || exit 1; git checkout -q --detach origin/main || exit 1
python3 -c 'import json,sys; [print(n,t) for n,t in json.load(open(sys.argv[1]))]' $1 | while read -r n t; do
  git read-tree --reset -u $t || exit 1
  { cat $2/$n; printf '\nCo-Authored-By: Claude Opus 5.6 <noreply@anthropic.com>\nClaude-Session: https://claude.ai/code/session_01TiDLnvLVtFr2uMyUkzn9zG\n'; } | git commit -q -F - || exit 1
  [ "$(git rev-parse HEAD^{tree})" = $t ] || { echo "$n: another tree"; exit 1; }
done
git tag -f clean-4961 HEAD > /dev/null; git log --oneline origin/main..HEAD | cat
