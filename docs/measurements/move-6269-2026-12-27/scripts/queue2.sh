#!/bin/bash
# queue.sh COMMIT [PART...]: what the merge queue runs and all2.sh doesn't: the other gates, the AVX2 version's gates, the correctness tests under three
# sanitizers, and the fuzzers. The commands are those of drawn.yml, hosts.yml and hosted-correctness.yml
S=/tmp/claude-0/s/807251852245/scratchpad; export PATH=$(ls -d ~/.cache/buster/toolchain/*/llvm-23.1.4)/bin:$PATH; C=$1; shift; PARTS=${*:-gates v3 address thread memory fuzz}
say() { echo "$(date -u +%T) $*"; }; L=$S/dbg/queue; mkdir -p $L; I=/home/user/wf-inputs
tree() { W=$S/queue-$1; git -C $S/cand worktree remove --force $W 2>/dev/null; rm -rf $W; git -C $S/cand worktree add -q --detach $W $C && cd $W; }
gates() { local n=$1; shift; build/wf_gates "$@" --inputs $I --clang "$(command -v clang)" --tmp /dev/shm/q$n > $L/$n.log 2>&1; say "$n: exit $?, $(grep -c 'GATE.*PASS' $L/$n.log) gates pass; $(grep 'GATE.*FAIL\|FAIL:' $L/$n.log | head -2 | cut -c1-200 | tr '\n' '|')"; rm -rf /dev/shm/q$n; }
detectors() { export RUNNER_TEMP=$L/t$1 GITHUB_ENV=$L/env$1; rm -rf $RUNNER_TEMP; mkdir -p $RUNNER_TEMP; : > $GITHUB_ENV; clang -std=c17 -O2 -Wall -Wextra -Werror -fno-strict-aliasing src/buster/tools/ci/sanitizers.c -o $RUNNER_TEMP/sanitizers && $RUNNER_TEMP/sanitizers configure $RUNNER_TEMP/sanitizer-reports > $L/$1.conf 2>&1; say "$1: detectors set: exit $?"; set -a; . <(sed -E "s/^([A-Z_]+)=(.*)$/\1='\2'/" $GITHUB_ENV); set +a; $RUNNER_TEMP/sanitizers probe $RUNNER_TEMP/sanitizer-probes > $L/$1.probe 2>&1; say "$1: detectors work: exit $?"; }
for p in $PARTS; do
  (tree $p || exit 1
  case $p in
    gates) clang -std=c17 -O2 -w src/tests/compiler/gates.c -o build/wf_gates -lm -lpthread 2>/dev/null || { mkdir -p build; clang -std=c17 -O2 -w src/tests/compiler/gates.c -o build/wf_gates -lm -lpthread; }
      gates m1 --only build,msan,equiv; gates t1 --only build,tsan,csmith,number,gen;;
    t1) mkdir -p build; clang -std=c17 -O2 -w src/tests/compiler/gates.c -o build/wf_gates -lm -lpthread; gates t1b --only build,csmith,number,gen;;
    v3) mkdir -p build; clang -std=c17 -O2 -w src/tests/compiler/gates.c -o build/wf_gates -lm -lpthread; export BUSTER_HOST_ARCH=v3
      gates v3-1 --except opt,san --arch v3 --linker clang; gates v3-2 --only build,opt,san --arch v3 --linker clang; gates v3-3 --only msan,equiv --arch v3 --linker clang; gates v3-4 --only tsan,csmith,number,gen --arch v3 --linker clang;;
    address|thread|memory) export BUSTER_HOST_ARCH=vector BUSTER_SANITIZER=$p BUSTER_SANITIZER_OPTIMIZATION=3 BUSTER_LINKER=lld; detectors $p
      ./build.sh --config Release > $L/$p.build 2>&1; say "$p: build exit $?"
      build/compiler parallel --jobs 4 --timeout 1800 src/buster/tools/ci/correctness.tests > $L/$p.log 2>&1; say "$p: tests exit $?, $(grep '^parallel: [0-9]* commands' $L/$p.log | tail -1 | cut -c1-150)"; grep '^== .*: failed' $L/$p.log | cut -c1-160
      $RUNNER_TEMP/sanitizers audit $RUNNER_TEMP/sanitizer-reports > $L/$p.audit 2>&1; say "$p: no unexpected report: exit $?";;
    fuzz) export BUSTER_HOST_ARCH=vector BUSTER_SANITIZER=address BUSTER_SANITIZER_OPTIMIZATION=3 BUSTER_FUZZ_AVAILABLE=1 BUSTER_LINKER=lld GITHUB_EVENT_NAME=merge_group; detectors fuzz
      python3 -I - .github/workflows/drawn.yml $L <<'PY'
import sys,re
t=open(sys.argv[1]).read().split('\n'); out=sys.argv[2]; steps=[]; i=0
while i<len(t):
    m=re.match(r'      - name: (.*)',t[i])
    if m:
        s={'name':m[1],'env':{},'run':None,'if':''}; i+=1
        while i<len(t) and not re.match(r'      - ',t[i]) and not re.match(r'  \S',t[i]):
            l=t[i]
            if l.startswith('        if: '): s['if']=l[12:]
            if l=='        env:':
                i+=1
                while re.match(r'          [A-Z_]+: ',t[i]): k,v=t[i].strip().split(': ',1); s['env'][k]=v; i+=1
                continue
            m2=re.match(r'        run: (.*)',l)
            if m2:
                if m2[1].startswith('*'): s['alias']=m2[1][1:]
                else:
                    a=re.match(r'&(\S+)',m2[1]); body=[]; i+=1
                    while i<len(t) and (t[i].startswith('          ') or not t[i].strip()): body.append(t[i][10:]); i+=1
                    s['run']='\n'.join(body)
                    if a: s['anchor']=a[1]
                    continue
            i+=1
        steps.append(s)
    else: i+=1
an={s['anchor']:s['run'] for s in steps if 'anchor' in s}
n=0
for s in steps:
    if ("'fl1'" in s['if'] or "'fw1'" in s['if']) and 'parent compiler objects' not in s['name']:
        n+=1; body=s['run'] or an[s['alias']]
        open('%s/fuzz-%02d.sh'%(out,n),'w').write('# '+s['name']+'\nset -eo pipefail\n[ ! -s "$GITHUB_ENV" ] || . <(sed -E "s/^([A-Z_]+)=(.*)$/export \\1=\'\\2\'/" "$GITHUB_ENV")\n'+''.join("export %s='%s'\n"%e for e in s['env'].items())+body+'\n')
PY
      for f in $L/fuzz-*.sh; do timeout 900 bash $f > ${f%.sh}.log 2>&1; say "fuzz: exit $?: $(head -1 $f | cut -c3-90)"; done
      $RUNNER_TEMP/sanitizers audit $RUNNER_TEMP/sanitizer-reports > $L/fuzz.audit 2>&1; say "fuzz: no unexpected report: exit $?";;
  esac; cd $S && git -C $S/cand worktree remove --force $S/queue-$p); done
