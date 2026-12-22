# mut_lit.py TREE PART: plants each fault in TREE alone, builds, and runs the suites that should notice.
import subprocess,sys
tree,part=sys.argv[1],int(sys.argv[2]); S=tree+'/src/buster/compiler/'
L,X,K,I=S+'foreign_literals.c',S+'executable_impl.c',S+'foreign_debug_strings.c',S+'import.c'
M=[
('relocated-section',L,"atoms->fixup_count[atom] == 0 &&","atoms->fixup_count[atom] != UINT32_MAX &&"),
('open-section',L,"atoms->bytes[atom][size - 1] == 0;","atoms->bytes[atom][size - 1] < 255;"),
('biased-inside',L,"!(section->size - at > 4 && section->bytes[at + 3] == 0)","!(section->size - at > 4 && section->bytes[at + 3] == 0 && at > UINT32_MAX)"),
('spanning-symbol',L,"(size > 1 && (size >","(size > UINT32_MAX && (size >"),
('end-symbol',L,"if (value >= section->size ||","if (value > section->size ||"),
('first-string',L,"(int32_t)(place - literals->firsts[s])","(int32_t)(place + literals->firsts[s])"),
('whole-base',L,"link_fixup_addend(link, fixup) + (int64_t)bases[s] - (int64_t)literals->firsts[s]","link_fixup_addend(link, fixup) + (int64_t)bases[s]"),
('debug-meanings',L,"        if (literals->meanings != 0)\n        {\n            foreign_literals_meanings","        if (literals->meanings != 0 && lane > UINT16_MAX)\n        {\n            foreign_literals_meanings"),
('crowded-bucket',L,"    if (same == 0)\n","    if (same == 0 && at == UINT32_MAX)\n"),
('debug-base',X,"addresses[strings->symbol] - strings->symbol_place","addresses[strings->symbol]"),
('debug-run',X,".compact_strings != 0 && patch->debug->strings[map_idx].symbol == 0)",".compact_strings != 0)"),
('aligned-one-lane',K,"const bool packed = pool->align_mask == 0;","const bool packed = pool->align_mask == 0 || lanes == 1;"),
('aligned-lanes',K,"+ 1 + align_mask) & ~align_mask;","+ 1 + (align_mask & 7)) & ~(align_mask & 7);"),
('aligned-tail',K,"                pool->merged_bytes = pool->end;\n","                pool->merged_bytes = pool->end + 1;\n"),
('aligned-gap',K,"            memset(pool->merged + at, 0, gap);\n","            memset(pool->merged + at, gap > 9 ? 1 : 0, gap);\n"),
('vector-section-type',I,"_mm512_mask_mov_epi64(_mm512_set1_epi64(BUSTER_LINK_SYMBOL_SECTION), (__mmask8)tls_atom","_mm512_mask_mov_epi64(_mm512_set1_epi64(BUSTER_LINK_SYMBOL_NOTYPE), (__mmask8)tls_atom"),
('exact-section-type',I,"BUSTER_LINK_SYMBOL_TLS : BUSTER_LINK_SYMBOL_SECTION;","BUSTER_LINK_SYMBOL_TLS : BUSTER_LINK_SYMBOL_NOTYPE;"),
('script-last-answer',X,"skip_group = skip_group || !(addend","skip_group = !(addend"),
('pool-in-map',S+'foreign_driver.c',"unit == 0 && link->atoms.class[atom] == BUSTER_LINK_CLASS_STRINGS &&","unit == 1 && link->atoms.class[atom] == BUSTER_LINK_CLASS_STRINGS &&"),
('pool-alignment',L,"home ? (uint8_t)pool : 0;","home ? (uint8_t)(pool != 0 ? 1 : 0) : 0;"),
]
ONLY=sys.argv[3:]
for i,(name,path,a,b) in enumerate([m for m in M if not ONLY or m[0] in ONLY]):
    if i%2!=part: continue
    text=open(path).read()
    if text.count(a)!=1: print('NOT PLANTED',name,text.count(a),flush=True); continue
    open(path,'w').write(text.replace(a,b))
    r=subprocess.run(['./build.sh'],cwd=tree,capture_output=True,text=True)
    if r.returncode: print(name,'DID NOT BUILD',(r.stdout+r.stderr)[-500:],flush=True)
    else:
        out=[]
        for t in (['test-foreign'],['test-import']):
            q=subprocess.run(['timeout','150','build/compiler']+t,cwd=tree,capture_output=True,text=True)
            bad=[l for l in q.stdout.split('\n') if ('failure' in l or 'failed' in l) and ' 0 fail' not in l]
            out.append('%s exit %d %s'%(t[0],q.returncode,'; '.join(x.strip()[:90] for x in bad[:2])))
        print('caught  ' if any('exit 0' not in o for o in out) else 'SURVIVED',name,'|',' | '.join(out),flush=True)
    open(path,'w').write(text)
print('part',part,'done',flush=True)
