#!/bin/bash
S=/tmp/claude-0/s/004906390430/scratchpad; M=$S/mut12; rm -rf $M; mkdir -p $M
cat > $M/m.py <<'P'
import sys
L='src/buster/compiler/c_wavefront_lex.c'; P='src/buster/compiler/c_wavefront_pp.c'; W='src/buster/compiler/c_wavefront_lower.c'
MUT={
 'coldescape':(L,"(before == '\\n' && !wf_newline_escaped(src, floor, line))","(before == '\\n')"),
 'fastescape':(L,"src[pos - 1u] == '\\n' && (src[pos - 2u] & 0xaeu) != 0x0cu","src[pos - 1u] == '\\n'"),
 'comment':(L,"if (!result && (before == '\\n' || before == '/'))","if (!result && before == '\\n')"),
 'percent':(L,"c1 == ':' && wf_hash_starts_line(eng, pos)","c1 == ':'"),
 'bodyflag':(P,"            else\n            {\n                eng->saw_stray = true;\n            }\n","            else\n            {\n            }\n"),
 'sweepstr':(W," | _mm512_mask_cmpeq_epi8_mask(rm, k, vstr)",""),
 'sweeppaste':(W," | _mm512_mask_cmpeq_epi8_mask(rm, k, vpaste)",""),
 'record':(L,"        eng->lex_hash_pos = (uint32_t)pos;\n",""),
 'lonecr':(L,"bool result = before == '\\r' || ","bool result = "),
 'reset':('src/buster/compiler/c_wavefront.c',"    eng->lex_hash_pos = 0u;\n",""),
 'ifsweep':(P,"while (i < n && !wf_tok_is_stray(toks[i].kind))","while (i < n && toks[i].kind != WF_TOK_STRAY)"),
 'floor':(L,"eng->lex_hash_pos >= floor && eng->lex_hash_pos < pos ?","eng->lex_hash_pos < pos ?"),
 'upper':(L,"eng->lex_hash_pos >= floor && eng->lex_hash_pos < pos ?","eng->lex_hash_pos >= floor ?"),
 'both':(L,"eng->lex_hash_pos >= floor && eng->lex_hash_pos < pos ?","eng->lex_hash_pos != 0u ?"),
 'tokfile':(L,"from_src && at > p && at < pos","from_src"),
 'control':(L,"    if (BUSTER_LIKELY(wf_hash_starts_line(eng, pos)))","    if (BUSTER_LIKELY(wf_hash_starts_line(eng, pos)))"),
 'always':(L,"    if (BUSTER_LIKELY(wf_hash_starts_line(eng, pos)))","    if (true)"),
}
n=sys.argv[1]; f,a,b=MUT[n]; s=open(f).read(); assert s.count(a) in ((1,) if n!='reset' else (2,)),(n,s.count(a)); open(f,'w').write(s.replace(a,b))
P
one(){ n=$1; mkdir -p $M/$n && cd /home/user/buster && cp -r src tools tests $M/$n/ && cd $M/$n && python3 -I $M/m.py $n || { echo "$n: not planted"; return; }
  nice clang -O1 -march=native -fno-strict-aliasing -w -fno-pie -static -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start -Isrc tools/wavefront/wf_cc.c -o buster-wf-cc || { echo "$n: no build"; return; }
  sh tests/wavefront/pptok/check.sh $M/$n/buster-wf-cc > pptok.txt 2>&1; a=$?; cp $S/h12/buster-wf-opt buster-wf-opt; sh tests/wavefront/values/check.sh $M/$n/buster-wf-cc > values.txt 2>&1; b=$?
  echo "$n: pptok exit $a ($(grep -o '[0-9]* wrong,' pptok.txt | tail -1)), values exit $b: $(grep -v "^value fixtures" values.txt | grep -oE "^(hash_[a-z_]*|stray row [0-9]*|splice_[a-z_]*)" | sort -u | head -4 | tr "\n" " ")"; rm -rf src tools tests; }
export -f one; export S M
printf '%s\n' ${MUTS:-control coldescape fastescape comment percent bodyflag sweepstr sweeppaste record lonecr reset ifsweep always floor upper both tokfile} | xargs -P 4 -I{} bash -c 'one {}'
