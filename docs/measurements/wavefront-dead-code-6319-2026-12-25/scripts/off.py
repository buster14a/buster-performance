import subprocess,re,sys
f=sys.argv[1]
def go(a,b,c,scale):
    ips={}
    for l in open(f'cy.{c}.{a}'):
        k,ip=l.split(); ips[int(ip,16)]=ips.get(int(ip,16),0)+int(k)
    o=[]; st=None
    for l in subprocess.run(['objdump','-d','--no-show-raw-insn','-M','intel',b,'--disassemble='+f],capture_output=True,text=True).stdout.splitlines():
        m=re.match(r'^\s*([0-9a-f]+):\t(.*)$',l)
        if m:
            ip=int(m[1],16); st=st or ip; o.append((ip-st,ips.get(ip,0)*scale,m[2]))
    return o
for c,runs,sn in(('lua',3*10*48*.9,1),('sqlite',3*10*40*.9,27/26)):
    s=100003/runs/1000; b=go('base','bin/base.0',c,1); n=go('new','bin/new.0',c,sn)
    print(c,'total %.0fk %+.0fk'%(sum(x[1] for x in b)*s,(sum(x[1] for x in n)-sum(x[1] for x in b))*s))
    B={x[0]:x for x in b}; d=sorted(((x[1]-B[x[0]][1])*s,x[0],x[2],B[x[0]][1]*s) for x in n if x[0] in B)
    for v,o,t,bb in d[::-1][:12]+d[:5]: print(f'   {v:+6.1f}k of {bb:6.1f}k  +{o:x} {t[:90]}')
