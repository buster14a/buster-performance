# faults.py TREE PART OF: plants each fault of the daemon's merged patches in TREE alone, builds buster-ld, and runs
# tests/foreign/daemon.c, which should fail
import subprocess,sys
tree,part,of=sys.argv[1],int(sys.argv[2]),int(sys.argv[3]); S=tree+'/src/buster/compiler/'
M,D,L,X,R=S+'buster_ld_merged.c',S+'buster_ld_daemon.c',S+'foreign_literals.c',S+'executable_impl.c',S+'foreign_driver.c'
F=[
('cie-bytes',M,"memcmp(old_bytes + at, new_bytes + at, end - at) == 0 && daemon_fixups_equal","daemon_fixups_equal"),
('cie-fixups',M," && daemon_fixups_equal(old, new, at, end, &one, &other);"," && (daemon_fixups_equal(old, new, at, end, &one, &other) || true);"),
('cie-fixup-target',M," && old->targets[*one] == new->targets[*other] &&"," &&"),
('new-frame-reference',D,"valid = valid && !(pooled && link->atoms.class[link->symbols.atom[target]] == BUSTER_LINK_CLASS_EH_FRAME);",""),
('old-frame-reference',M,"result = link->atoms.class[link->symbols.atom[fixups->targets[f]]] != BUSTER_LINK_CLASS_EH_FRAME;",""),
('run-pointer',M,"(uint32_t)(address + written + (at + 4 - from))","(uint32_t)(address + at + 4 + 0 * written)"),
('run-place',D,"                                .foff = foff + written,\n","                                .foff = foff + runs[r].from,\n"),
('run-fixups',D,"                                .from = runs[r].from,\n","                                .from = 0,\n"),
('kept-cie-dropped',M,"if (valid && cies[next].dropped)","if (valid)"),
('string-shared',M,"    return found == 1;\n","    return found >= 1;\n"),
('string-padding',M,"    if (found > 1)\n","    if (found > 1 && !compact)\n"),
('string-changed',M,"starts != 0 && i < length; i += 1)","starts != 0 && i < 1; i += 1)"),
('string-present',M," && !daemon_pool_has(merged->merged, merged->merged_bytes, string);"," && (!daemon_pool_has(merged->merged, merged->merged_bytes, string) || true);"),
('string-twice',M,"result = !same || daemon_literal_pool(literals, strings[j].section) != pool;","result = same || true;"),
('string-other-pool',M,"result = !same || daemon_literal_pool(literals, strings[j].section) != pool;","result = !same;"),
('string-whole',M,"bool result = count == 0 || literals->whole_count == 0;","bool result = true;"),
('string-end',M,"result = _mm512_mask_testn_epi8_mask(lanes, old, old) == _mm512_mask_testn_epi8_mask(lanes, new, new);","result = true;"),
('string-late-byte',M,"if (byte >= done)","if (byte >= done && byte < 64)"),
('pool-kept-old',D,"                        memcpy(literals->pools[daemon_literal_pool(literals, strings[i].section)]->merged + strings[i].place, strings[i].bytes, strings[i].length);\n",""),
('section-addend',D,"                                        rel.r_addend = addend;\n",""),
('merged-symbol',D,"if (osec == SHN_COMMON || merged)","if (osec == SHN_COMMON || (merged && false))"),
('moved-personality',D,"(cap->section_sizes[EXECUTABLE_SECTION_EH_FRAME_HDR] != 0 || pooled))\n                {\n                    valid = false;","(cap->section_sizes[EXECUTABLE_SECTION_EH_FRAME_HDR] != 0))\n                {\n                    valid = false;"),
('atoms-moved',R,"            foreign_literals_follow(&literals, atom_places);\n","            if (atom_places == 0) { foreign_literals_follow(&literals, atom_places); }\n"),
('string-hash',D,"                    daemon_mark_chunks_dirty(cap, dirty_chunks, dirty_list, &dirty_count, place, strings[i].length);\n",""),
('header-size',D,".address = cap->image_base + cap->atom_addresses[pa->atom], .size = span };",".address = cap->image_base + cap->atom_addresses[pa->atom], .size = pa->new_size };"),
('one-frame',D,"                            frame_count += 1;\n","                            frame_count = 1;\n"),
('frame-tie',D,"result = _mm512_mask_cmpgt_epi64_mask(lanes, here, next) == 0;","result = _mm512_mask_cmpgt_epi64_mask(lanes, _mm512_srai_epi64(here, 32), _mm512_srai_epi64(next, 32)) == 0;"),
('capture-place',X,".place = pool->places[run->cies[c].id],",".place = pool->places[0],"),
]
ONLY=sys.argv[4:]; F=[f for f in F if not ONLY or f[0] in ONLY]
subprocess.run(['clang','-std=gnu2x','-O2','-Wall','-Wextra','-Werror',tree+'/tests/foreign/daemon.c','-o',tree+'/test-daemon'],check=True)
for i,(name,path,a,b) in enumerate(F):
    if i%of!=part: continue
    text=open(path).read()
    if text.count(a)!=1: print('NOT PLANTED',name,text.count(a),flush=True); continue
    open(path,'w').write(text.replace(a,b))
    r=subprocess.run(['./build.sh','--config','Release','--target','buster-ld'],cwd=tree,capture_output=True,text=True)
    if r.returncode: print(name,'DID NOT BUILD',[l for l in (r.stdout+r.stderr).split('\n') if 'error' in l][:2],flush=True)
    else:
        q=subprocess.run(['timeout','200',tree+'/test-daemon',tree+'/build/buster-ld','/root/.cache/buster/toolchain/4444af0bee44de2d/llvm-23.1.4/bin/clang'],capture_output=True,text=True)
        bad=[l.split('FAIL: ')[1] for l in q.stdout.split('\n') if 'FAIL' in l]
        print('caught  ' if q.returncode==1 and bad else 'NO VERDICT' if q.returncode else 'SURVIVED',name,'|',len(bad),'|','; '.join(x[-60:] for x in bad[:2]),flush=True)
    open(path,'w').write(text)
print('part',part,'done',flush=True)
