import sys,re,glob
R=sys.argv[1]; n=0
for P in glob.glob(R+'/tools/wavefront/*.[ch]')+glob.glob(R+'/src/buster/compiler/*.[ch]'):
    s=open(P).read()
    m=re.search(r'((?:static |inline |__attribute__\(\([^)]*\)\)+ |_Noreturn |BUSTER_\w+ )*void wf_sys_exit\(int \w+\)\n\{\n)',s)
    if m: s=s.replace(m.group(1),'int __llvm_profile_write_file(void);\n'+m.group(1)+'    __llvm_profile_write_file();\n'); open(P,'w').write(s); n+=1; print(P)
print('patched',n)
