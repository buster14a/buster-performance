#!/bin/bash
# v35.sh COMMIT: hosts.yml's item v3-5, the fuzzer of the AVX2 version, by the workflow's own steps
S=/tmp/claude-0/s/807251852245/scratchpad; export PATH=$(ls -d ~/.cache/buster/toolchain/*/llvm-23.1.4)/bin:$PATH; W=$S/queue-v35; L=$S/dbg/queue
git -C $S/cand worktree remove --force $W 2>/dev/null; rm -rf $W; git -C $S/cand worktree add -q --detach $W $1 && cd $W || exit 1
export RUNNER_TEMP=$L/tv35 GITHUB_ENV=$L/envv35 GITHUB_EVENT_NAME=merge_group BUSTER_HOST_ARCH=v3 BUSTER_SANITIZER=address; rm -rf $RUNNER_TEMP $L/v35-*; mkdir -p $RUNNER_TEMP; : > $GITHUB_ENV
python3 -I - .github/workflows/hosts.yml $L <<'PY'
import sys,re
t=open(sys.argv[1]).read().split('\n'); n=0
for i,l in enumerate(t):
    m=re.match(r'      - name: (.*)',l)
    if m and ('fuzz' in m[1].lower() or 'fatal sanitizer policy' in m[1] or 'unexpected sanitizer' in m[1]):
        j=i+1
        while not re.match(r'        run: \|',t[j]): j+=1
        b=[]; j+=1
        while j<len(t) and (t[j].startswith('          ') or not t[j].strip()): b.append(t[j][10:]); j+=1
        n+=1; open('%s/v35-%d.sh'%(sys.argv[2],n),'w').write('# '+m[1]+'\nset -eo pipefail\n[ ! -s "$GITHUB_ENV" ] || . <(sed -E "s/^([A-Z_]+)=(.*)$/export \\1=\'\\2\'/" "$GITHUB_ENV")\n'+'\n'.join(b)+'\n')
PY
for f in $L/v35-*.sh; do timeout 900 bash $f > ${f%.sh}.log 2>&1; echo "$(date -u +%T) v3-5: exit $?: $(head -1 $f | cut -c3-100)"; done
cd $S && git -C $S/cand worktree remove --force $W
