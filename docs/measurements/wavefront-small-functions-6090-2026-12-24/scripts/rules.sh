#!/bin/bash
# rules.sh SHIP NAME=ROWS-LOOP-COST-FEW-ONCE...: buster-wf-opt of the small tree for the Zen 5 host with each rule, as SHIP/bin/NAME-p0
set -e; ship=/home/user/w/bench2/$1; shift; T=/home/user/w/ruletree; rm -rf $T; mkdir -p $T $ship/bin
cd /home/user/w/small && git ls-files -z -c -o --exclude-standard | grep -zv "^docs/" | xargs -0 cp --parents -t $T
python3 -I - <<'P'
import re
p='/home/user/w/ruletree/src/buster/compiler/c_wavefront_opt_inline.c'; t=open(p).read()
i=t.index("static const WfInlRule wf_inl_fast = { "); j=t.index("\n",i); line=t[i:j]
v=dict(re.findall(r'\.(\w+) = (-?\d+)u?',line)); new=line
for k in v: new=re.sub(r'\.'+k+r' = -?\d+u?','.'+k+' = R_'+k.upper(),new)
t=t[:i]+''.join(f"#ifndef R_{k.upper()}\n#define R_{k.upper()} {x}\n#endif\n" for k,x in v.items())+new+t[j:]
open(p,'w').write(t)
P
for a in "$@"; do n=${a%%=*}; IFS=- read r l c f k <<< "${a#*=}"; /home/user/w/bench2/build-one.sh $ship/bin $T $n "-DR_ROWS=$r -DR_LOOP=$l -DR_COST=$c -DR_FEW=$f -DR_CALL=${k:-12}" 0 & [ $(jobs -r | wc -l) -ge 4 ] && wait -n; done; wait; ls $ship/bin
