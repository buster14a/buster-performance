#!/bin/bash
# glue.sh WORKTREE OUT: runs the step of 9700x.yml that has all glue fixtures, with its own text, in a worktree
S=/tmp/claude-0/s/807251852245/scratchpad; cd "$1" || exit 1
python3 - "$2.sh" <<'PY'
import sys,yaml
w=yaml.safe_load(open('.github/workflows/9700x.yml'))
found=[s['run'] for j in w['jobs'].values() for s in j.get('steps',[]) if "glue and the 9700X" in s.get('name','')]
assert len(found)==1; open(sys.argv[1],'w').write(found[0])
PY
export PATH=$(ls -d ~/.cache/buster/toolchain/*/llvm-23.1.4)/bin:$PATH RUNNER_TEMP=$2.temp GITHUB_WORKSPACE=$1 GITHUB_STEP_SUMMARY=$2.summary; rm -rf $RUNNER_TEMP; mkdir -p $RUNNER_TEMP
unset GITHUB_ACTIONS; bash -euo pipefail "$2.sh" > "$2.log" 2>&1; echo "exit $?" >> "$2.log"
