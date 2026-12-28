p='src/buster/compiler/engine.h'; s=open(p).read()
a='''    BUSTER_WF_HOT_PAD_SPACE
    ".popsection\\n"
);
#else
#define BUSTER_WF_HOT_HEAD_ALIGN 4096'''
assert a in s
s=s.replace(a,'''    BUSTER_WF_HOT_PAD_SPACE
    ".popsection\\n"
);
#if (BUSTER_WF_HOT_PAD_BYTES) == 3696
__asm__(".pushsection .text.wf_warm_fe,\\"ax\\",@progbits\\n.space 64, 0xcc\\n.popsection\\n"); // moves this pad off pad 0's page offset
#endif
#else
#define BUSTER_WF_HOT_HEAD_ALIGN 4096''')
open(p,'w').write(s)
