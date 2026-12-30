# slices.py DRIVER...: a type name in a struct body that waits, and one in an expression, at every distance from the file's start
import subprocess,sys
S='/tmp/claude-0/s/848741719886/scratchpad/'
bad={d:[] for d in sys.argv[1:]}
def sizes(cmd,src):
    r=subprocess.run(cmd+['-w','-c',src,'-o','/dev/shm/sl.o'],capture_output=True,text=True)
    return r.stderr[:100] if r.returncode else subprocess.run(['llvm-nm-23','-S','--defined-only','/dev/shm/sl.o'],capture_output=True,text=True).stdout.split('\n') and sorted((l.split()[3],int(l.split()[1],16)) for l in subprocess.run(['llvm-nm-23','-S','--defined-only','/dev/shm/sl.o'],capture_output=True,text=True).stdout.split('\n') if len(l.split())==4)
for k in range(0,220):
    s='struct B { char m[sizeof(char[3]) + sizeof(char[4])]; };\nstruct A { struct B b; };\n'+'int x;\n'*(k//3)+';'*(k%3)+'\nchar v[sizeof(char[sizeof(struct A) + sizeof(char[7]) + sizeof(char[8]) + sizeof(char[9])])];\n'
    open('/dev/shm/sl.c','w').write(s)
    for d in bad:
        r=sizes([S+d],'/dev/shm/sl.c'); v=dict(r).get('v') if isinstance(r,list) else r
        if v!=31: bad[d].append((k,v))
for d in bad: print(d,len(bad[d]),bad[d][:12])
