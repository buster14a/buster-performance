# variants.py LD INPUT OUT: three equal-size edits of an object each of a large link, text, letter and fde, each of which
# LD's daemon patches with the default options and with both that merge: OUT/EDIT/{a,b}.o and OUT/EDIT/object, its path
import sys,os,subprocess,random
src=open('../fuzz/fuzz.py').read(); ld,inp,out=sys.argv[1:4]
head=src[:src.index("objs=[]")]; sys.argv=['x',ld,inp,'','5','1']; exec(head); shutil.rmtree(D)
os.makedirs(out,exist_ok=True); order=objects[:]; R.shuffle(order)
def patched(path,base,edit,opts):
    d='/dev/shm/v5900-%d'%os.getpid(); os.makedirs(d); s=d+'/s'; l=[d+'/o.o' if a==path else a for a in line]
    open(d+'/o.o','wb').write(base); p=subprocess.Popen([ld,'--daemon','--socket',s],stderr=subprocess.DEVNULL)
    while not os.path.exists(s): time.sleep(.01)
    e=dict(os.environ,BUSTER_LD_SOCKET=s); ok=[]
    for b in (None,edit,base):
        if b is not None: open(d+'/o.o','wb').write(b)
        q=subprocess.run([ld,'--time']+opts+l+['-o',d+'/out'],env=e,capture_output=True); ok.append(q.returncode==0 and b'write' not in q.stdout+q.stderr)
    subprocess.run([ld,'--stop','--socket',s]); p.wait(); shutil.rmtree(d); return ok[1] and ok[2]
for kind,m in (('text',m_text),('letter',m_letter),('fde',m_fde)):
    done=False
    for i in order[:60]:
        o=Obj(line[i])
        for _ in range(2 if kind=='letter' else 1):
            o.b[:]=o.orig
            if m(o) and o.b!=o.orig and all(patched(line[i],bytes(o.orig),bytes(o.b),x) for x in (['--merge-strings','--dedup-unwind'],[])):
                v=out+'/'+kind; os.makedirs(v,exist_ok=True); open(v+'/object','w').write(line[i]); open(v+'/a.o','wb').write(o.orig); open(v+'/b.o','wb').write(o.b)
                print(inp,kind,line[i].split('/')[-1],len(o.orig),'bytes',flush=True); done=True; break
        if done: break
