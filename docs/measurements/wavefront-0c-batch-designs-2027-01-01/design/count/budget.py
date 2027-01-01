# The budget of whole.md: counts of this session, prices, and the rows that they give. Cycles in millions on the 9700X.
V,S,ME=.30,.19,.037        # cycles an instruction of vector code (today's vector functions: 0.307 there), of scalar code; thousand cycles a misprediction in bodies
B=.21                      # the jump pass: 1.7 of its instructions a token are vector code, the rest scalar
Z,MH=.58,.014              # the new passes by their cycles here: what one is there (today's seven vector functions that wait for no large table: 0.307 there, 0.532 here; limits/ gives the same), and a misprediction here
I9,M9=.989,.94             # the 9700X's instructions and mispredictions for one counted here
P={
 'sqlite3.c':dict(tok=671.739,body=542.731,rows={'lexer':(8.44,39.3,3.7),'names':(9.09,16.6,3.6),'directives':(13.67,70.1,5.2),'macro expansion':(8.98,45.3,3.6),'declarations':(13.21,47.9,3.6),'encoder and object':(5.98,6.4,1.7),'rest':(1.98,12.0,.9)},
   kernel=(3.3,3.2),bodies=(43.74,312.0,21.6),predicted=95,esc=18.2,helper=(3.1,15.0),serial=(5.90,24.3),chunks=89,rounds=15.2,mops=27.8,
   given=(.1417,9.257),marks=(6.77,10.8,2.36),chain=(40.4,26.0,20.07),walk=(4.29,57.6),bulk=(9.08,5.7),names=(2.26,10.0),places=(.77,.6,.42),     # instructions and mispredictions a (thousand) body token; the third number: cycles here
   decl=(5.37,2.9,2.23),today=(3.68,15.2),leave=.015,                                                # local declarations: the list pass with the stream's share, and a scan ahead for `&` in functions longer than a chunk (11% and 51% of the tokens, 0.6 instructions, 0.3 cycles); today's functions in all; the share that they keep
   second=[('mixed widths, casts, assignments between types',6.4,.50,3.3,.7),('constants',1.25,.20,.8,.7),('?:',1.25,.15,.7,.7)],init=(0,0,0)), # thousands of operators, today's functions for them, the share that part 3 covers
 'raddbg_main.c':dict(tok=2950.,body=1444.775,rows={'lexer':(49.41,87.8,15.8),'names':(53.11,77.1,18.1),'directives':(37.11,159.0,13.5),'macro expansion':(52.62,125.9,15.2),'declarations':(103.58,155.5,24.7),'encoder and object':(15.73,7.0,4.5),'rest':(26.24,59.6,7.6)},
   kernel=(22.1,20.6),bodies=(150.19,576.7,66.3),predicted=137,esc=131.7,helper=(34.0,100.0),serial=(22.2,58.5),chunks=240,rounds=18.8,mops=47.5,
   given=(.4020,17.17),marks=(8.15,17.5,2.98),chain=(40.54,24.3,20.59),walk=(2.85,24.7),bulk=(5.42,5.8),names=(1.74,3.8),places=(1.65,1.2,.94),
   decl=(6.34,2.3,2.50),today=(10.38,25.1),leave=.119,
   second=[('structures by value',37.7,5.7,36.9,.8),('constants',15.4,3.85,5.9,.7),('?:',7.0,.70,2.0,.7)],init=(27.3,7.3,6.7)),
}
scalar=lambda i,m: i*I9*S+m*M9*ME          # M instructions, K mispredictions
# What the two experiments on the 9700X gave (RESULT-1.md, RESULT-2.md), million cycles: parts 1 and 2 against their budget; the operators that leave, handover included;
# today's functions for the elements of lists in bodies, which that number holds too (leave/early-9700x.slow.txt). Part 3 isn't built and isn't counted here.
MEASURED={'sqlite3.c':dict(first=.7,leave=5.51,lists=.18),'raddbg_main.c':dict(first=-.6,leave=32.42,lists=4.85)}
looks=lambda p,n: ((p[2]-p[1]*MH)*Z+p[1]*M9*ME)*n
for p,d in P.items():
    n=d['body']/1000; print('\n##',p)
    i,m,c=d['bodies']; other=(d['predicted']*n-i*I9)*S                       # work of the replay's bodies that my rows have in other stages
    w=c-scalar(i,m)-other
    print('bodies today: %.1f M instructions, %.0f K mispredictions: %.1f + %.1f, other stages %.1f, waits %.1f = %.1f'%(i*I9,m*M9,i*I9*S,m*M9*ME,other,w,c))
    f=(d['helper'][0]+d['esc']*.03,d['helper'][1]+.3*d['esc'])               # an operator that leaves: today's function for it, and 30 instructions and 0.3 mispredictions to get there
    l1i=d['chunks']*860*8/1e6                                                # the passes' code, 55 KB, once a chunk from L2
    merge=d['mops']*.0234*I9*V; chain=(d['chain'][0]*n+d['mops']*.0234,d['chain'][1]*n); fixed=(d['serial'][0]-d['today'][0],d['serial'][1]-d['today'][1])
    g=(d['given'][0]*3+d['given'][1]*.06,d['given'][1]*.2)                      # not built: 3 instructions a name for the mark of a type name, 60 and 0.2 mispredictions for the type of a cast
    C={'given':scalar(*g),'marks':looks(d['marks'],n),'chain':looks(d['chain'],n)+merge+l1i,'names':scalar(d['names'][0]*n,d['names'][1]*n)+looks(d['places'],n),'fixed':scalar(*fixed),'ops':scalar(*f),
       'walk':1.08*n*I9*V+scalar((d['walk'][0]-1.08)*n,d['walk'][1]*n),'bulk':d['bulk'][0]*n*I9*B+d['bulk'][1]*n*M9*ME,'today':scalar(*d['today']),'decl':looks(d['decl'],n)+d['leave']*scalar(*d['today'])}
    ww=w*((d['names'][0]+d['walk'][0]-1.08)*n+d['serial'][0]+f[0])/i         # waits stay with what stays scalar
    s1=c-other-ww-sum(C[k] for k in ('given','marks','chain','names','fixed','ops','walk','today')); s2a=C['walk']-C['bulk']; s2b=C['today']-C['decl']
    mi=(chain[1]+(d['marks'][1]+d['names'][1]+d['places'][1]+d['walk'][1])*n+d['serial'][1]+f[1])*M9
    print('part 1 saves %.2f: mispredictions %.0f to %.0f K %+.1f, waits %+.1f, code from L2 %+.1f, instructions %+.1f'%(s1,m*M9,mi,(mi-m*M9)*ME,ww-w,l1i,-s1-(mi-m*M9)*ME-(ww-w)-l1i))
    print('part 2 saves %.2f: jumps %.2f - %.2f = %.2f, local declarations %.2f - %.2f = %.2f'%(s2a+s2b,C['walk'],C['bulk'],s2a,C['today'],C['decl'],s2b))
    own=gi=gm=0
    for k,o,ii,mm,q in d['second']: own+=o*q*.035*V; gi+=ii*q; gm+=mm*q; print('   %-47s %5.1f K operators, %.2f M / %.1f K: %.2f M cycles today, %.2f saved'%(k,o,ii,mm,scalar(ii,mm),q*scalar(ii,mm)-o*q*.035*V))
    o,ii,mm=d['init']; dec=scalar(ii,mm); own+=o*.035*V; loops=4*d['rounds']*d['chunks']*.4*ME/1e3; s3=scalar(gi,gm)+dec-own-loops
    print('part 3 saves %.2f: initializer elements %.1f K, %.2f today; the new kernels %.2f, their loops %.2f'%(s3,o,dec,own,loops))
    tot=sum(r[2] for r in d['rows'].values())+d['kernel'][0]+c; sk=d['kernel'][0]-d['kernel'][1]; des=tot-s1-s2a-s2b-s3-sk
    print('today %.1f, design %.2f; kernel %.1f; only part 1 %.1f; without 1 and 3: %.1f, without 2: %.1f, without 3: %.1f'%(tot,des,sk,tot-s1,des+s1+s3,des+s2a+s2b,des+s3))
    q=MEASURED[p]; new=des+s3+q['first']-C['ops']+q['leave']-q['lists']
    print('MEASURED: operators that leave %.2f instead of %.2f: %.0f cycles for each of %.1f K; the whole %.1f, today %.1f: %+.1f'%(q['leave'],C['ops'],q['leave']*1e3/d['esc'],d['esc'],new,tot,new-tot))
    print('   level with today at %.1f M for them, %.0f cycles each'%(q['leave']-(new-tot),(q['leave']-(new-tot))*1e3/d['esc']))
    T=d['tok']; row=lambda k,x,y,w_,cc: print('| %s | %.1f / %.3f / %.1f: %.1f |'%(k,x*I9*1000/T,y*M9/T,w_,cc))
    row('type names, types of casts (1)',*g,0,C['given']); row('marks (1)',d['marks'][0]*n,d['marks'][1]*n,0,C['marks']); row('rounds and kernels (1)',*chain,l1i,C['chain']); row('names, scopes, slots (1)',(d['names'][0]+d['places'][0])*n,(d['names'][1]+d['places'][1])*n,0,C['names'])
    row('jumps and labels (2)',d['bulk'][0]*n,d['bulk'][1]*n,0,C['bulk']); row('local declarations (2)',d['decl'][0]*n+d['leave']*d['today'][0],d['decl'][1]*n+d['leave']*d['today'][1],0,C['decl'])
    row('second kernels (3)',own/V/I9,loops/ME/M9,0,own+loops); row("operators by today's functions",f[0]-gi,f[1]-gm,0,C['ops']-scalar(gi,gm)); row('starts and ends of functions, returns of structures, ...',*fixed,ww,C['fixed']+ww)
    print('| elsewhere | %.1f |   bodies %.1f, declarations %.1f'%(other,c-s1-s2a-s2b-s3+dec,d['rows']['declarations'][2]-dec))
