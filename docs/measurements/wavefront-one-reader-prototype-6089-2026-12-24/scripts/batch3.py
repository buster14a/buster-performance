import subprocess,re,os
S='/tmp/claude-0/s/895168080754/scratchpad/'; D=S+'bu/'
def run(c):
    r=subprocess.run(c,capture_output=True,text=True,errors='replace'); return r.returncode,re.sub(r'^.*compile failed \([^)]*\): ','',r.stderr.split('\n')[0])[:95]
n=0
for l in open(S+'t/batch3.txt'):
    name,u=l.rstrip('\n').split('|',1); p=D+'b3_'+name+'.c'; open(p,'w').write(u+'\n'); n+=1
    A=run([S+'bin/pr/wf-cc-m','-w','-c',p,'-o',D+'a.o']); O=run([S+'bin/pr/wf-opt-m','-O2','-w','-c',p,'-o',D+'b.o']); M=run([S+'bin/m251/wf-opt','-O2','-w','-c',p,'-o',D+'m.o']); c=run(['clang','-w','-fsyntax-only',p])[0]
    if A!=O or O[0] not in(0,1): print(('LOST ' if A[0] and not O[0] else 'CRASH' if O[0] not in(0,1) else 'only ' if O[0] and not A[0] else 'msg  '),name,'| clang','refuses' if c else 'accepts','| cc',A[1],'| opt',O[1] if O[0] in(0,1) else O[0],'| main','as cc' if M==A else 'as opt' if M==O else M)
print(n,'units')
