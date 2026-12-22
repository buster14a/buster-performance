# faults.py TREE PART OF [NAMES]: plants each fault of the constants' and wide strings' merge in TREE alone, builds, and runs
# test-foreign and tests/foreign/daemon.c, one of which should fail
import subprocess,sys
tree,part,of=sys.argv[1],int(sys.argv[2]),int(sys.argv[3]); S=tree+'/src/buster/compiler/'
L,C,G,M=S+'foreign_literals.c',S+'foreign_constants.c',S+'foreign_gc_link.c',S+'buster_ld_merged.c'
F=[
('alignment',L,"const uint32_t alignment = atoms->alignment_log2[atom] > size_log2 ? atoms->alignment_log2[atom] : size_log2;","const uint32_t alignment = size_log2;"),
('named-section',L," && atoms->section[atom].length == 0);",");"),
('partial-entry',L," && sized && size % entry == 0;"," && sized;"),
('open-string',L,"        result = !strings || memcmp(bytes + size - entry, &zero, entry) == 0;\n","        result = !strings || narrow || memcmp(bytes + size - entry, &zero, entry) == 0 || zero == 0;\n"),
('gc-flags',G,"                link->atoms.flags[state->atoms[atom]] = original->atoms.flags[atom];\n",""),
('gc-entsize',G,"                link->atoms.entsize[state->atoms[atom]] = original->atoms.entsize[atom];\n",""),
('symbol-over-constants',L,"        result = (value & (entry - 1)) + size <= entry;\n","        result = (value & (entry - 1)) + size <= entry || true;\n"),
('symbol-over-strings',C,"        result = character == 0;\n","        result = character == 0 && end == 0;\n"),
('biased-constant',L,"        biased = foreign_literals_relative(kind) && (!started || foreign_literals_size_log2(pool) < 4);\n","        biased = foreign_literals_relative(kind) && kind == 0;\n"),
('biased-small-constant',L,"(!started || foreign_literals_size_log2(pool) < 4);","!started;"),
('biased-padding',L,"else if (!started || _bzhi_u64(at, foreign_literals_alignment_log2(pool)) != 0)","else if (!started)"),
('inside',L,"        result = (map->compact_strings[at >> size_log2] & BUSTER_EXECUTABLE_DEBUG_STRING_COMPACT_MASK) + inside;\n","        result = map->compact_strings[at >> size_log2] & BUSTER_EXECUTABLE_DEBUG_STRING_COMPACT_MASK;\n"),
('wide-zeros',C,"return size_log2 == 1 ? _mm512_testn_epi16_mask(block, block) : _mm512_testn_epi32_mask(block, block);","return _mm512_testn_epi16_mask(block, block);"),
('map-index',C,"        section->index[bucket] = starts != 0 ? before : whole < section->count ? whole : section->count;\n","        section->index[bucket] = starts != 0 ? before : whole * 0;\n"),
('least',C,"                bool least = !placed || me >= word;\n","                bool least = true;\n"),
('firsts',C,"            at += taken;\n","            at += size;\n"),
('padding-bytes',C,"_mm512_mask_storeu_epi8(pool->merged + at, _bzhi_u64(~0ull, (uint32_t)taken), entry_bytes);","_mm512_mask_storeu_epi8(pool->merged + at, _bzhi_u64(~0ull, (uint32_t)size), _mm512_or_si512(entry_bytes, _mm512_setzero_si512())); memset(pool->merged + at + size, 1, taken - size);"),
('places',C,"_mm512_or_si512(_mm512_andnot_si512(mask, entries), places)","places"),
('table-cleared',L,"                memset(entries->table + range.begin, 0, (range.end - range.begin) * sizeof(*entries->table));\n",""),
('pool-class',L,"            link->atoms.class[atom] = BUSTER_LINK_CLASS_STRINGS;\n",""),
('pool-number',L,"foreign_constants_section(literals->pools[pool], s - literals->pool_begin[pool], ","foreign_constants_section(literals->pools[pool], s - begin, "),
('daemon-constant',M,"    bool result = foreign_literals_bytes(literals->pool_of[s]) || memcmp(old_bytes, new_bytes, size) == 0;\n","    bool result = true;\n"),
]
ONLY=sys.argv[4:]; F=[f for f in F if not ONLY or f[0] in ONLY]
T='/root/.cache/buster/toolchain/4444af0bee44de2d/llvm-23.1.4/bin/clang'
subprocess.run(['clang','-std=c17','-O2',tree+'/tests/foreign/daemon.c','-o',tree+'/test-daemon'],check=True)
for i,(name,path,a,b) in enumerate(F):
    if i%of!=part: continue
    text=open(path).read()
    if text.count(a)!=1: print('NOT PLANTED',name,text.count(a),flush=True); continue
    open(path,'w').write(text.replace(a,b))
    r=subprocess.run(['./build.sh','--config','Release'],cwd=tree,capture_output=True,text=True)
    if r.returncode: print(name,'DID NOT BUILD',[l for l in (r.stdout+r.stderr).split('\n') if 'error' in l][:2],flush=True)
    else:
        q=subprocess.run(['timeout','300',tree+'/build/compiler','test-foreign'],cwd=tree,capture_output=True,text=True)
        bad=[l.strip() for l in (q.stdout+q.stderr).split('\n') if l.startswith('  foreign command string literals')]
        d=subprocess.run(['timeout','200',tree+'/test-daemon',tree+'/build/buster-ld',T],capture_output=True,text=True)
        bad+=['daemon: '+l.split('FAIL: ')[1] for l in d.stdout.split('\n') if 'FAIL' in l]
        print('caught  ' if (q.returncode or d.returncode) and bad else 'NO VERDICT' if q.returncode or d.returncode else 'SURVIVED',name,'|',len(bad),'|','; '.join(x[-90:] for x in bad[:2]),flush=True)
    open(path,'w').write(text)
print('part',part,'done',flush=True)
