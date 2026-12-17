import sys
p=sys.argv[1]
s=open(p).read()
anchor="""        result = frames[0].out_cnt;
    }
    return result;
}
"""
assert s.count(anchor)==1
s=s.replace(anchor,anchor+"""
#ifdef WF_COLD_PAD
// Layout experiment only (#5332): WF_COLD_PAD bytes in the cold section, never run.
#define WF_COLD_PAD_STR2(x) #x
#define WF_COLD_PAD_STR(x) WF_COLD_PAD_STR2(x)
__attribute__((noinline, cold, used)) static void wf_pp_layout_pad_cold(void)
{
    __asm__ volatile(".skip " WF_COLD_PAD_STR(WF_COLD_PAD) ", 0x90");
}
#endif
""")
open(p,'w').write(s)
