import subprocess,sys
src=open('gen.py').read(); exec(src.split("print(len(A)")[0].replace('sys.argv[1]',"''")); hd=src.split("hd='")[1].split("'\n")[0].encode().decode('unicode_escape')
def comp(D,L,name,x):
    open('m.c','w').write(hd+''.join(L)); q=subprocess.run([D+'/'+x[0]]+x[1:]+['-w','-c','m.c','-o',name],capture_output=True,text=True); return (open(name,'rb').read(),'') if q.returncode==0 else (None,q.stderr)
for x in (['buster-cc'],['buster-opt','--wf-opt','-O2']):
    same=diff=ref=0
    for L in (A,B):
        for j in range(0,len(L),8):
            a=comp('/root/t4/m4',L[j:j+8],'m1.o',x); b=comp('/root/t4/c15',L[j:j+8],'m2.o',x)
            for one in ([L[j:j+8]] if a[0] and b[0] else [[y] for y in L[j:j+8]]):
                if len(one)==1: a=comp('/root/t4/m4',one,'m1.o',x); b=comp('/root/t4/c15',one,'m2.o',x)
                if a==b: same+=len(one); ref+=len(one) if a[0] is None else 0
                else: diff+=len(one); print('differs',one[0][:150]) if diff<20 else 0
    print(x[0],'same as main',same,'(refused alike',ref,') differ',diff)
