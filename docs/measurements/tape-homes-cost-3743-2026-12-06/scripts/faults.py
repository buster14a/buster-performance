# faults.py: each planted fault of the homes' census (buster#3743): the source changed, a Release build, test-tape's verdict.
import subprocess, sys, shutil
CC='src/buster/compiler/c_tape_cc.c'; TY='src/buster/compiler/c_tape_types.c'
F=[
 ('run-carry: a run of parentheses does not carry into the next block', CC, 'run = _addcarry_u64(run, lparen, opens, &carried);', 'run = (unsigned char)(_addcarry_u64(run, lparen, opens, &carried) & 0);'),
 ('run-marks: the name after a run of parentheses is not marked', CC, '| named_run | stops;', '| (named_run & 0u) | stops;'),
 ('member-far: the token two after a block\'s last is not read', CC, '(uint32_t)(kinds[far] == TAPE_LBRACKET)) << 63;', '(uint32_t)(kinds[far] == TAPE_LBRACKET)) << 63 & 0u;'),
 ('member-near: a member one token after the name, not two', CC, '>> 1) | member_far;', '>> 0) | member_far;'),
 ('before: the token before a block\'s first is not read', CC, '        behind = ~UINT64_C(0);', '        behind = ~UINT64_C(1);'),
 ('two-before: the token two before a block\'s first two is not read', CC, '        two_behind = ~UINT64_C(0);', '        two_behind = ~UINT64_C(3);'),
 ('marks-rank: the marks of the body\'s last block are not read', CC, '__builtin_popcountll(last->marks & through) - marks_first)', '__builtin_popcountll(last->marks & 0u) - marks_first)'),
 ('names-rank: the names of the body\'s first block before it are counted', CC, '__builtin_popcountll(first->names & below);', '__builtin_popcountll(first->names & 0u);'),
 ('marks: no mark is written', CC, 'BUSTER_TAPE_CENSUS_MARKS4(census, mark_list, marking, marked, pad, |=, BUSTER_TAPE_CENSUS_MARK);', 'BUSTER_TAPE_CENSUS_MARKS4(census, mark_list, marking, marked, pad, |=, 0u);'),
 ('stop: asm does not stop the census', CC, 'halt |= (uint32_t)(census[BUSTER_TAPE_CENSUS_STOP] != 0);', 'halt |= 0u * (uint32_t)(census[BUSTER_TAPE_CENSUS_STOP] != 0);'),
 ('special: a call of setjmp\'s family leaves the homes', CC, 'keys &= (uint32_t)((special | halt) != 0) - 1u;', 'keys &= (uint32_t)((special & 0u) != 0 || halt != 0) - 1u;'),
 ('firsts: no name is a body\'s first', CC, 'const uint8_t first_ = _subborrow_u32(0, *word_, BUSTER_TAPE_CENSUS_ONE, word_);', 'const uint8_t first_ = 0 & _subborrow_u32(0, *word_, BUSTER_TAPE_CENSUS_ONE, word_);'),
 ('uses: a name counted once is a candidate', CC, '#define BUSTER_TAPE_HOME_USES 3u', '#define BUSTER_TAPE_HOME_USES 1u'),
 ('end: the body ends at half its tokens', CC, 'const uint32_t end = pos + ((scan->closers[closer] - pos) & (0u - found));', 'const uint32_t end = pos + (((scan->closers[closer] - pos) / 2u) & (0u - found));'),
 ('refill-depth: a refill forgets the braces open', TY, 'cc->window_scan.depth = tape_cc_scan_depth(&cc->window_scan, tape->kinds, keep);', 'cc->window_scan.depth = 0u * tape_cc_scan_depth(&cc->window_scan, tape->kinds, keep);'),
 ('typedef: an object of a typedef\'s type no home has is not marked', CC, '|= BUSTER_TAPE_CENSUS_MARK & (0u - typed);', '|= BUSTER_TAPE_CENSUS_MARK & (0u - typed) & 0u;'),
 ('parameter: a parameter of a type no home has is not marked', CC, '                census[id] |= BUSTER_TAPE_CENSUS_MARK;', '                census[id] |= 0u;'),
 ('greatest: the five least counts are chosen', CC, 'const uint32_t key = _mm512_reduce_max_epu32(top); \\', 'const uint32_t key = _mm512_reduce_min_epu32(_mm512_mask_mov_epi32(_mm512_set1_epi32(-1), _mm512_test_epi32_mask(top, top), top)); \\'),
 ('greatest-many: of more than 16 candidates the greatest is taken five times', CC, '_mm512_cmplt_epu32_mask(key, _mm512_set1_epi32((int32_t)below))', '_mm512_cmple_epu32_mask(key, _mm512_set1_epi32((int32_t)below))'),
 ('lanes: 260 names left are 4 lanes (main\'s)', CC, '#define BUSTER_TAPE_CENSUS_LANES(n) ((__mmask16)(_bzhi_u32(0xffffu, (n)) | (0u - (uint32_t)((n) >= 16u))))', '#define BUSTER_TAPE_CENSUS_LANES(n) ((__mmask16)(_bzhi_u32(0xffffu, (n))))'),
 ('give-back: a name\'s word is not given back', CC, '(census)[BUSTER_TAPE_CENSUS_ID(ids, lane)] = word & BUSTER_TAPE_CENSUS_SPECIAL', '(census)[BUSTER_TAPE_CENSUS_ID(ids, lane)] = word'),
]
only=sys.argv[1:]
for name,path,old,new in F:
    key=name.split(':')[0]
    if only and key not in only: continue
    src=open(path).read()
    if src.count(old)!=1:
        print(f'{key}\tNOT PLANTED ({src.count(old)} matches)',flush=True); continue
    open(path,'w').write(src.replace(old,new))
    try:
        b=subprocess.run(['./build.sh','--config','Release'],capture_output=True,text=True)
        if b.returncode!=0:
            print(f'{key}\tBUILD FAILED\t'+(b.stdout+b.stderr).strip().splitlines()[-1][:200],flush=True); continue
        t=subprocess.run(['./build/compiler','test-tape'],capture_output=True,text=True,timeout=900)
        out=(t.stdout+t.stderr).strip().splitlines()
        fail=[l for l in out if 'fail' in l.lower() or 'differ' in l.lower() or 'expected' in l.lower() or 'left the path' in l.lower()]
        print(f'{key}\texit {t.returncode}\t{name.split(": ",1)[1]}\t'+((fail[0] if fail else (out[-1] if out else ''))[:260] if t.returncode!=0 else 'PASSED: not caught'),flush=True)
    finally:
        open(path,'w').write(src)
