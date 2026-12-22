#!/bin/bash
# plant one fault per guard of the fix in a copy of the tree; the pptok matrix or values/check.sh's rows must fail
S=/tmp/claude-0/s/004906390430/scratchpad; M=$S/mut; rm -rf $M; mkdir -p $M
cat > $M/m.py <<'P'
import sys
L='src/buster/compiler/c_wavefront_lex.c'; P='src/buster/compiler/c_wavefront_pp.c'
MUT={
 'vecquote':(P," &\n                                 _mm512_cmpneq_epi64_mask(_mm512_and_si512(a, _mm512_set1_epi64(0xff00)), _mm512_set1_epi64(0x2700));",";"),
 'scalarquote':(P," && src[q + 1u] != '\\'' && src[q + 2u] == '\\''"," && src[q + 2u] == '\\''"),
 'prefix':(P,"const bool simple_prefix = plain || src[off] == 'L';","const bool simple_prefix = true;"),
 'lbyte':(P," && (plain || src[q + 1u] < 0x80u))",")"),
 'splice4':(L,"end - pos == 4u && (int32_t)cval >= 0","end - pos == 4u"),
 'rawnl':(L," && src[p] != '\\n' && src[p] != '\\r')\n        {\n            const uint8_t e",")\n        {\n            const uint8_t e"),
 'bodybad':(P,"if (cc.ty != 0u && cc.ty != BUSTER_WF_CHAR_BAD)","if (cc.ty != 0u)"),
 'keepcopy':(P,"cc.ty == BUSTER_WF_CHAR_BAD ? wf_pp_lit_src_keep_cold(eng, buf + start, n, src_off) : wf_lit_src_at","false ? 0u : wf_lit_src_at"),
}
n=sys.argv[1]; f,a,b=MUT[n]; s=open(f).read(); assert s.count(a)==1,(n,s.count(a)); open(f,'w').write(s.replace(a,b))
P
one(){ n=$1; mkdir -p $M/$n && cd /home/user/buster && cp -r src tools tests $M/$n/ && cd $M/$n && python3 -I $M/m.py $n || { echo "$n: not planted"; return; }
  nice clang -O1 -march=native -fno-strict-aliasing -w -fno-pie -static -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start -Isrc tools/wavefront/wf_cc.c -o cc || { echo "$n: no build"; return; }
  sh tests/wavefront/pptok/check.sh $M/$n/cc > pptok.txt 2>&1; a=$?; cp $S/head/buster-wf-opt buster-wf-opt; mv cc buster-wf-cc; sh tests/wavefront/values/check.sh $M/$n/buster-wf-cc > values.txt 2>&1; b=$?
  echo "$n: pptok exit $a ($(grep -o '[0-9]* wrong' pptok.txt | tail -1)), values exit $b"; }
export -f one; export S M
printf '%s\n' vecquote scalarquote prefix lbyte splice4 rawnl bodybad keepcopy | xargs -P 4 -I{} bash -c 'one {}'
echo done
