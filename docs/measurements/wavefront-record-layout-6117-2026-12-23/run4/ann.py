import subprocess,sys,re
S,b=sys.argv[1:3]; c={int(l.split()[0],16):int(l.split()[1]) for l in open(b+'.cnt')}
o=subprocess.run(['objdump','-d','--no-show-raw-insn','--disassemble=wf_parse_struct_body_cold',f'{S}/{b}/buster-wf-cc'],capture_output=True,text=True).stdout
for l in o.splitlines():
    m=re.match(r'^\s*([0-9a-f]+):\t(.*)',l)
    if m and c.get(int(m[1],16),0)>=int(sys.argv[3]): print(c[int(m[1],16)],m[1],re.sub(r'\s+',' ',m[2]))
