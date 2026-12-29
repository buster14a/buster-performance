# dis.py EXE CNT FUNC: its instructions with their counts
import subprocess,sys
exe,cnt,fn=sys.argv[1:4]
c={int(l.split()[0],16):int(l.split()[1]) for l in open(cnt).read().split('\n')[1:] if l}
o=subprocess.run(['llvm-objdump','-d','--no-show-raw-insn','-M','intel','--disassemble-symbols='+fn,exe],capture_output=True,text=True).stdout
for l in o.split('\n'):
    a=l.strip().split(':')[0]
    try: n=c.get(int(a,16),0)
    except ValueError: continue
    print('%7d %s%s'%(n,'|' if int(a,16)%64<8 else ' ',l.strip()[:110]))
