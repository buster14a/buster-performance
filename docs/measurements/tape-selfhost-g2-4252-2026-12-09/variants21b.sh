#!/bin/bash
# variants21b.sh: measurement-only variants of vSHC (61be53a21) in wt-trial4645: vNA without the attribute chain's
# constructor/destructor/no_builtin arm, vNH without tape_cc_header_take's -Wgcc-compat check, vNAH without both.
W=/home/user/buster/build/wt-trial4645
OUT=/home/user/buster/build/selfhost-4252/bin21
na()
{
    python3 - "$W/src/buster/compiler/c_tape_types.c" <<'PY'
import sys
p=sys.argv[1]; s=open(p).read()
old='''                        else if (action - (uint32_t)TAPE_ATTRIBUTE_CONSTRUCTOR <= (uint32_t)TAPE_ATTRIBUTE_NO_BUILTIN - (uint32_t)TAPE_ATTRIBUTE_CONSTRUCTOR)
                        {
                            tape_cc_attribute_function_placed(cc, attributes, arguments, action);
                        }
'''
assert s.count(old)==1; s=s.replace(old,'')
old='static __attribute__((noinline, cold)) void tape_cc_attribute_function_placed('
assert s.count(old)==1; s=s.replace(old,'static __attribute__((unused, noinline, cold)) void tape_cc_attribute_function_placed(')
open(p,'w').write(s)
PY
}
nh()
{
    python3 - "$W/src/buster/compiler/c_tape_cc.c" <<'PY'
import sys
p=sys.argv[1]; s=open(p).read()
old='''        if (__builtin_expect(count >= 2u && cc->kinds[cc->pos - 1u] == TAPE_RPAREN && (cc->kinds[cc->pos - 2u] == TAPE_RPAREN || cc->kinds[cc->pos - 2u] == TAPE_STRING), 0))
        {
            tape_cc_definition_attributes(cc, first);
        }
'''
assert s.count(old)==1; s=s.replace(old,'')
old='static __attribute__((noinline, cold)) void tape_cc_definition_attributes('
assert s.count(old)==1; s=s.replace(old,'static __attribute__((unused, noinline, cold)) void tape_cc_definition_attributes(')
open(p,'w').write(s)
PY
}
for v in vNA vNH vNAH; do
    git -C $W checkout -q 61be53a21 -- . && git -C $W checkout -q --detach 61be53a21 || exit 1
    case $v in vNA) na ;; vNH) nh ;; vNAH) na; nh ;; esac
    git -C $W diff --stat | tail -1
    /home/user/buster/build/selfhost-4252/zen5-build.sh $W > $OUT/$v-build.log 2>&1 || { echo "$v build failed"; tail -30 $OUT/$v-build.log; exit 1; }
    git -C $W diff > $OUT/$v.patch
    cp --reflink=never $W/build/compiler $OUT/$v
    echo "$v $(sha256sum < $OUT/$v | cut -c1-64)"
done
git -C $W checkout -q 61be53a21 -- .
git -C $W status -s | head -3
