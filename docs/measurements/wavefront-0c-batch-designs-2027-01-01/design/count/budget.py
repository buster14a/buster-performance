# The budget of whole.md: counts of this session, prices, and the rows that they give. Cycles in millions on the 9700X.
V,S,M,ME=.30,.19,.033,.037          # cycles an instruction of vector code (today's vector functions: 0.310 there, 0.567 here; the chain: 0.525 here), of scalar code, a misprediction, one in bodies
B=.21                               # the jump pass: 1.7 of its instructions a token are vector code, the rest scalar
I9,M9=.989,.94                      # the 9700X's instructions and mispredictions for one counted here
P={
 'sqlite3.c':dict(tok=671.739,body=542.731,rows={'lexer':(8.44,39.3,3.7),'names':(9.09,16.6,3.6),'directives':(13.67,70.1,5.2),'macro expansion':(8.98,45.3,3.6),'declarations':(13.21,47.9,3.6),'encoder and object':(5.98,6.4,1.7),'rest':(1.98,12.0,.9)},
   kernel=(3.3,3.2),bodies=(43.74,312.0,21.6),predicted=95,
   chain=(42.5,26.0),chunks=89,rounds=15.2,walk=(4.29,57.6),bulk=(9.08,5.7),mops=27.8,names=(2.43,20.1),serial=(5.90,24.3),esc=18.2,helper=(3.1,15.0),serial2=(2.0,10.0),
   # what part 3 takes: thousands of operators, and today's functions for them in M instructions and K mispredictions, and the share that the new kernels cover
   second=[('mixed widths, casts, assignments between types',6.4,.50,3.3,.7),('constants',1.25,.20,.8,.7),('?:',1.25,.15,.7,.7)],init=(0,0,0)),
 'raddbg_main.c':dict(tok=2950.,body=1444.775,rows={'lexer':(49.41,87.8,15.8),'names':(53.11,77.1,18.1),'directives':(37.11,159.0,13.5),'macro expansion':(52.62,125.9,15.2),'declarations':(103.58,155.5,24.7),'encoder and object':(15.73,7.0,4.5),'rest':(26.24,59.6,7.6)},
   kernel=(22.1,20.6),bodies=(150.19,576.7,66.3),predicted=137,
   chain=(42.7,24.3),chunks=240,rounds=18.8,walk=(2.85,24.7),bulk=(5.42,5.8),mops=47.5,names=(1.90,11.4),serial=(22.2,58.5),esc=131.7,helper=(34.0,100.0),serial2=(4.5,12.0),
   second=[('structures by value',37.7,5.7,36.9,.8),('constants',15.4,3.85,5.9,.7),('?:',7.0,.70,2.0,.7)],init=(27.3,7.3,6.7)),
}
for p,d in P.items():
    n=d['body']/1000
    print('\n##',p)
    i,m,c=d['bodies']; other=(d['predicted']*n-i*I9)*S                       # work of the replay's bodies that my rows have in other stages
    w=c-i*I9*S-m*M9*ME-other
    print('bodies today: %.1f M instructions %.0f K mispredictions; %.1f + %.1f + %.1f of other stages + waits %.1f = %.1f'%(i*I9,m*M9,i*I9*S,m*M9*ME,other,w,c))
    f=(d['helper'][0]+d['esc']*.03,d['helper'][1]+.3*d['esc'])               # an operator that leaves: today's function for it, 30 instructions and 0.3 mispredictions to get there
    vec=d['chain'][0]*n+1.08*n+d['mops']*.0234
    sca=(d['walk'][0]-1.08)*n+d['names'][0]*n+d['serial'][0]+f[0]
    mis=d['chain'][1]*n+d['walk'][1]*n+d['names'][1]*n+d['serial'][1]+f[1]
    l1i=d['chunks']*860*8/1e6                                                # the passes' code, 55 KB, once a chunk from L2
    vi,si,mi=vec*I9,sca*I9,mis*M9; ww=w*si/(i*I9)
    new=vi*V+si*S+mi*ME+ww+l1i+other; s1=c-new
    print('part 1: vector %.1f M, scalar %.1f M, mispredictions %.0f K, waits %.1f + %.1f: %.1f M cycles, saves %.1f'%(vi,si,mi,ww,l1i,new,s1))
    print('   mispredictions %+.1f, instructions %+.1f, waits %+.1f, code %+.1f'%((mi-m*M9)*ME,vi*V+si*S-i*I9*S,ww-w,l1i))
    dm=(d['bulk'][1]-d['walk'][1])*n; dv=(d['bulk'][0]*B-1.08*V)*n; ds=-(d['walk'][0]-1.08)*n
    s2a=-(dm*M9*ME+dv*I9+ds*I9*S); s2b=d['serial2'][0]*I9*S+d['serial2'][1]*M9*ME
    print('part 2: jumps %.2f, local declarations, addresses, frames %.2f'%(s2a,s2b))
    own=0; gi=gm=0
    for k,o,ii,mm,q in d['second']: own+=o*q*.035*V; gi+=ii*q; gm+=mm*q; print('   %-50s %5.1f K operators, %.2f M / %.1f K: %.2f M cycles today, %.2f saved'%(k,o,ii,mm,ii*I9*S+mm*M9*ME,q*(ii*I9*S+mm*M9*ME)-o*q*.035*V))
    o,ii,mm=d['init']; dec=ii*I9*S+mm*M9*ME; own+=o*.035*V; loops=4*d['rounds']*d['chunks']*.4*ME/1e3
    s3=gi*I9*S+gm*M9*ME+dec-own-loops
    print('   initializer elements %.1f K, %.2f M cycles today in the declarations; the new kernels %.2f, their loops %.2f'%(o,dec,own,loops)); print('part 3: saves %.2f'%s3)
    tot=sum(r[2] for r in d['rows'].values())+d['kernel'][0]+c
    sk=d['kernel'][0]-d['kernel'][1]; des=tot-s1-s2a-s2b-s3-sk
    print('today %.1f, design %.1f; kernel %.1f; only part 1 %.1f; without 1 and 3: %.1f, without 2: %.1f, without 3: %.1f'%(tot,des,sk,tot-s1,des+s1+s3,des+s2a+s2b,des+s3))
    R=[('rounds and kernels (1)',(d['chain'][0]*n+d['mops']*.0234)*I9,d['chain'][1]*n*M9,l1i,V),
       ('second kernels (3)',own/V,loops/ME,0,V),
       ("operators by today's functions",(f[0]-gi)*I9,(f[1]-gm)*M9,0,S),
       ('jumps and labels (2)',d['bulk'][0]*n*I9,d['bulk'][1]*n*M9,0,B),
       ('names, local declarations, frames (2)',(d['names'][0]*n+d['serial'][0]-d['serial2'][0])*I9,(d['names'][1]*n+d['serial'][1]-d['serial2'][1])*M9,ww,S)]
    s=other
    for k,x,y,w_,pr in R: cc=x*pr+y*ME+w_; s+=cc; print('| %s | %.1f / %.3f / %.1f: %.1f |'%(k,x*1000/d['tok'],y/d['tok'],w_,cc))
    print('| elsewhere | %.1f |   bodies %.1f, declarations %.1f'%(other,s,d['rows']['declarations'][2]-dec))
