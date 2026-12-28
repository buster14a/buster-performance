# alt.py NAME: in /dev/shm/lowt (at b2-base) writes the alternative NAME
import sys,subprocess
R='/dev/shm/lowt/'; n=sys.argv[1]
def load(f): return open(R+f).read()
def save(f,s): open(R+f,'w').write(s)
def main(f): return subprocess.run(['git','show','origin/main:'+f],cwd=R,capture_output=True,text=True).stdout
def cut(s,a,b): i=s.index(a); return i,s.index(b,i)
C='src/buster/compiler/'
if n=='warp4':
    f=C+'lex.c'; s=load(f); i,j=cut(s,'        // Four blocks at a time, up to the first that has a marker.\n','        uint64_t names = wf_skip_name_candidates(src + base, markers);\n')
    s=s[:i]+'''        const uint64_t markers = wf_skip_markers(src + pos);
        const uint64_t base = pos;
        pos += 64u;
'''+s[j:]; save(f,s)
elif n=='relas':
    f=C+'encode.c'; s=load(f); i,j=cut(s,'static void wf_write_relas(','// Attribute `weak` on any declaration of a name (#5572)')
    s=s[:i]+'''static void wf_write_relas(const WfEngine* eng, const WfObjReloc* relocs, uint32_t count, Elf64_Rela* out)
{
    for (uint32_t i = 0u; i < count; i += 1u)
    {
        const WfObjReloc* const r = relocs + i;
        const uint32_t esym = (r->sym_idx & UINT32_C(0x80000000)) != 0u ? (r->sym_idx & UINT32_C(0x7fffffff)) : (r->sym_idx < eng->sym_count ? eng->sym_remap[r->sym_idx] : 0u);
        out[i] = (Elf64_Rela){
            .r_offset = r->offset,
            .r_info = ELF64_R_INFO(esym, r->type),
            .r_addend = r->addend,
        };
    }
}

'''+s[j:]; save(f,s)
elif n=='plain':
    f=C+'encode.c'; s=load(f); a='        if (BUSTER_LIKELY(n == 4u))\n'; assert s.count(a)==1; save(f,s.replace(a,'        if (n == 5u)\n'))
elif n=='strtab':
    f=C+'encode.c'; s=load(f); i,j=cut(s,'                            if (BUSTER_LIKELY(sl <= 32u && (noff & BUSTER_WF_IDENT_SRC_BIT) != 0u &&\n','                            strtab_dst[strtab_w + sl] = 0;\n')
    save(f,s[:i]+'                            memcpy(strtab_dst + strtab_w, nm, sl);\n'+s[j:])
elif n=='kwguard':
    f=C+'intern.c'; s=load(f); m=main(f); h='static inline uint8_t wf_kw_kind_for_eng(const WfEngine* eng, uint32_t id)\n'; i=s.rindex(h); j=s.index('\n}\n',i); a=m.rindex(h); b=m.index('\n}\n',a); save(f,s[:i]+m[a:b]+s[j:])
elif n=='ctrl':
    f=C+'lower.c'; s=load(f); k=0
    for a,b in (('eng->ctrl, (size_t)n_ctrl * sizeof(WfCtrlFrame)','eng->ctrl, sizeof(saved_ctrl)'),('eng->ctrl_cont_lbl, (size_t)n_ctrl * sizeof(uint32_t)','eng->ctrl_cont_lbl, sizeof(saved_cont)'),('eng->ctrl_leaves, (size_t)n_ctrl * sizeof(uint8_t)','eng->ctrl_leaves, sizeof(saved_leaves)'),
      ('saved_ctrl, (size_t)n_ctrl * sizeof(WfCtrlFrame)','saved_ctrl, sizeof(saved_ctrl)'),('saved_cont, (size_t)n_ctrl * sizeof(uint32_t)','saved_cont, sizeof(saved_cont)'),('saved_leaves, (size_t)n_ctrl * sizeof(uint8_t)','saved_leaves, sizeof(saved_leaves)')): k+=s.count(a); s=s.replace(a,b)
    assert k==6,k
    i,j=cut(s,'    const uint32_t n_ctrl = ','\n'); s=s[:i]+s[j+1:]; save(f,s)
elif n=='offs':
    f=C+'pp.c'; s=load(f); a='    bool offs_zeroed = false;\n'; assert s.count(a)==1
    s=s.replace(a,'    memset(offs, 0, sizeof(offs));\n'); i,j=cut(s,'            if (BUSTER_UNLIKELY(!offs_zeroed))\n','            _mm512_mask_storeu_epi8((void*)(kinds + i), all, _mm512_set1_epi8((char)WF_TOK_INT));\n'); save(f,s[:i]+s[j:])
