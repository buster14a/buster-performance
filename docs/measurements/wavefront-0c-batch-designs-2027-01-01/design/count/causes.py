import re,sys
for c in ('sqlite3','lnk','raddbg'):
    t=open('%s.out'%c).read()
    tok=int(re.search(r'(\d+) tokens',t).group(1)); i=t.index('causes:'); body=t[i:].split('\n',1)[1]
    ent=[(int(m.group(1)),m.group(2).strip()) for m in re.finditer(r'(\d+) ([^|\n]+)',body)]
    cat={}
    def add(k,n): cat[k]=cat.get(k,0)+n
    for n,s in ent:
        p=s.split(); op=p[0]
        if op=='over': add('a call while a scratch register is live',n)
        elif op=='sizeof': add('sizeof and constants (known before the rounds)',n)
        elif op=='CAST' and 'imm' in s: add('sizeof and constants (known before the rounds)',n)
        elif re.search(r'\?\. ?i32\.imm$',s) and op in('-','+','*','<<','>>','&u','~','!','&','|','-u'): add('sizeof and constants (known before the rounds)',n)
        elif re.search(r'imm .*imm',s): add('sizeof and constants (known before the rounds)',n)
        elif re.search(r'\bstruct\.',s) and op in('call','arg','asg','cond','*','&u','mem','leaf'): add('structures by value',n)
        elif 'float' in s or 'f64' in s or 'f32' in s: add('floating point',n)
        elif 'bitfield' in s: add('bit-fields',n)
        elif op in('/','%'): add('/ and %',n)
        elif op=='CAST': add('other casts',n)
        elif op=='call': add('call results and indirect calls',n)
        elif op=='arg' and '?. ?.' in s: add('value or type that the recording lacks',n)
        elif '?. ?.' in s: add('value or type that the recording lacks',n)
        elif op in('+','-') and 'ptr' in s: add('pointer plus or minus an integer',n)
        elif op=='idx': add('index forms',n)
        elif op=='mem': add('member forms',n)
        elif op=='asg': add('assignments between types',n)
        elif op=='cond': add('conditions and returns',n)
        elif op=='op=': add('compound assignments',n)
        else: add('mixed widths and the rest: ',n)
    o=dict(re.findall(r'(\?|TERN|OPENI|INITC) (\d+)',t[t.index('other:'):].split('\n')[0]))
    add('initializer elements',int(o.get('INITC',0))+int(o.get('OPENI',0))); add('?:',int(o.get('?',0))+int(o.get('TERN',0)))
    tot=sum(cat.values()); print('\n%s: %d escapes, %.3f a token'%(c,tot,tot/tok))
    for k,n in sorted(cat.items(),key=lambda x:-x[1]): print('  %6d %4.1f%% %s'%(n,100*n/tot,k))
