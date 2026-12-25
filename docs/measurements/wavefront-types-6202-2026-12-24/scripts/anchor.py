import sys
R,mode=sys.argv[1:3]; P=R+'/src/buster/compiler/c_wavefront_base.h'
s=open(P).read()
a='#if defined(__clang__) && defined(__x86_64__)\n#define BUSTER_WF_PRESERVE_MOST '
assert s.count(a)==1
sec={'C':[('.text.wf_warm_fe',0xe10)],'D':[('.text',0xb30),('.text.wf_warm_be',0x640),('.text.wf_warm_fe',0xe10)]}[mode]
b='#define WF_X_STR_I(x) #x\n#define WF_X_STR(x) WF_X_STR_I(x)\n__asm__(\n'
for n,o in sec: b+=f'    ".pushsection {n},\\"ax\\",@progbits\\n.balign 4096\\n.space {o} + " WF_X_STR(BUSTER_WF_HOT_PAD_BYTES) ", 0xcc\\n.popsection\\n"\n'
s=s.replace(a,b+');\n\n'+a); open(P,'w').write(s)
