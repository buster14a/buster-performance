T=[('int',16),('int',8),('int',32),('short',4),('short',16),('unsigned char',1),('unsigned char',16),('signed char',64),('long long',8),('long long',16),('float',16),('float',4),('double',8),('double',32),('__int128',16),('__int128',32),('unsigned __int128',64),('long double',32),('__float128',32)]
print('int printf(const char*, ...); typedef unsigned char u8;static void sh(int id,const void*p,int n){printf("%d:",id);for(int i=0;i<n;i++)printf("%02x",((const u8*)p)[i]);printf("\\n");}\nstatic int cnt;')
c=[]
for i,(e,s) in enumerate(T):
    n=f's/sizeof({e})'.replace('s',str(s),1); ld=e=='long double'
    show=(lambda id,x:f'for(int j=0;j<(int)({n});j++){{__int128 t=(__int128)(({x})[j]*4);sh({id},&t,16);}}') if ld else (lambda id,x:f'{{__typeof__({x}) t={x};sh({id},&t,{s});}}')
    print(f'typedef {e} V{i} __attribute__((vector_size({s}))); static V{i} g{i},ga{i}[3]; static struct{{char c;V{i} v;}} gs{i}; static V{i}*p{i}(void){{cnt++;return &ga{i}[1];}}')
    ini='{'+f'({e})250,'+','.join(f'({e}){k*3-1}' for k in range(1,0))+'}'
    b=f'V{i} a; for(int j=0;j<(int)({n});j++) a[j]=({e})(j*37-1); g{i}=a;ga{i}[1]=a;ga{i}[2]=a;gs{i}.v=a;V{i} r;int k=2;V{i}*q=&ga{i}[1];'
    if e=='__int128' or 'unsigned __' in e: b+=f'a[0]=(({e})1<<64)-1;g{i}=a;'
    if e in('float','double'): b+='a[0]=0.5;'
    st=['r=a++;','r=++a;','r=a--;','r=--a;',f'r=g{i}++;',f'r=--g{i};',f'r=ga{i}[k]++;',f'r=++ga{i}[k];',f'r=(*p{i}())++;',f'r=--*p{i}();','r=*q++;',f'r=(*--q)++;',f'r=gs{i}.v--;',f'r=++gs{i}.v;','a++;','--a;',f'r=a+++a;'.replace('a+++a',f'(a++)+g{i}'),f'r=g{i}-(++a);',f'r=a++ + *p{i}();',f'r=*p{i}()+(++*q);' if 0 else 'r=a;',f'k=5*k+(int)(a++)[0]+3*(int)(--a)[0];',f'{{int z=7;r=(z+=2,a--);k=z;}}',f'(*p{i}())++;']
    if e not in('__int128','unsigned __int128') or 1:
        st+=[f'r=1-*p{i}();',f'r=*p{i}()-1;',f'*p{i}()+=1;',f'*p{i}()-=a;',f'ga{i}[k]+=*p{i}();',f'ga{i}[k]-=2;',f'k=3*k+(int)(-*p{i}())[1%({n})];']
    b2=''
    for j,x in enumerate(st):
        b2+=x+show(i*100+j,'r')+show(i*100+j,'a')+show(i*100+j,f'g{i}')+show(i*100+j,f'ga{i}[0]')+show(i*100+j,f'ga{i}[1]')+show(i*100+j,f'ga{i}[2]')+show(i*100+j,f'gs{i}.v')+f'printf("%d %d\\n",k,cnt);k=2;q=&ga{i}[1];\n'
    print(f'static void t{i}(void){{r{i}:;{b.replace("V%d r;"%i,"V%d r=a;"%i)}{b2}}}')
print('int main(void){'+''.join(f't{i}();' for i in range(len(T)))+'return 0;}')
