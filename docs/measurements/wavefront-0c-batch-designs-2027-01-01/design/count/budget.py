# The budget of whole.md: counts of this session, prices, and the rows that they give. Cycles in millions on the 9700X.
V,S,M,ME=.30,.19,.033,.037          # cycles an instruction of vector code (today's vector functions: 0.310 there, 0.567 here; the chain: 0.525 here), of scalar code, a misprediction, one in bodies
I9,M9=.989,.94                      # the 9700X's instructions and mispredictions for one counted here
P={
 'sqlite3.c':dict(tok=671.739,body=542.731,rows={'lexer':(8.44,39.3,3.7),'names':(9.09,16.6,3.6),'directives':(13.67,70.1,5.2),'macro expansion':(8.98,45.3,3.6),'declarations':(13.21,47.9,3.6),'encoder and object':(5.98,6.4,1.7),'rest':(1.98,12.0,.9)},
   kernel=(3.3,-.5),bodies=(43.74,312.0,21.6),predicted=95,
   chain=(43.4,37.5),chunks=89,walk=(5.17,56.5),bulk=(6.18,7.8),mops=27.8,names=(2.43,20.1),serial=(5.90,24.3),esc=18.2,helper=(3.1,15.0),second=.51,keep=1.0,serial3=(2.0,10.0)),
 'raddbg_main.c':dict(tok=2950.,body=1444.775,rows={'lexer':(49.41,87.8,15.8),'names':(53.11,77.1,18.1),'directives':(37.11,159.0,13.5),'macro expansion':(52.62,125.9,15.2),'declarations':(103.58,155.5,24.7),'encoder and object':(15.73,7.0,4.5),'rest':(26.24,59.6,7.6)},
   kernel=(22.1,-4.0),bodies=(150.19,576.7,66.3),predicted=137,
   chain=(43.7,30.7),chunks=240,walk=(3.39,24.2),bulk=(3.83,3.8),mops=47.5,names=(1.90,11.4),serial=(22.2,58.5),esc=131.7,helper=(34.0,100.0),second=.78,keep=.75,serial3=(4.5,12.0)),
}
for p,d in P.items():
    n=d['body']/1000
    print('\n##',p)
    i,m,c=d['bodies']; other=(d['predicted']*n-i*I9)*S                       # work of the replay's bodies that my rows have in other stages
    w=c-i*I9*S-m*M9*ME-max(other,0)
    print('bodies today: %.1f M instructions %.0f K mispredictions; %.1f + %.1f + %.1f of other stages + waits %.1f = %.1f'%(i*I9,m*M9,i*I9*S,m*M9*ME,other,w,c))
    vec=d['chain'][0]*n+1.08*n+d['mops']*.0234; 
    sca=[(d['walk'][0]-1.08)*n,d['names'][0]*n,d['serial'][0],d['helper'][0]+d['esc']*.03]
    mis=[d['chain'][1]*n,d['walk'][1]*n,d['names'][1]*n,d['serial'][1],d['helper'][1]+.3*d['esc']]
    si=sum(sca)*I9; vi=vec*I9; mi=sum(mis)*M9; ww=w*si/(i*I9)+d['chunks']*860*8/1e6        # the waits of what stays, and the passes' code, 55 KB, once a chunk from L2
    new=vi*V+si*S+mi*ME+ww+other
    print('part 1: vector %.1f M, scalar %.1f M, mispredictions %.0f K, waits %.1f: %.1f M cycles, saves %.1f'%(vi,si,mi,ww,new,c-new))
    a=d['esc']*d['second']; hi=(d['helper'][0]+d['esc']*.03)/d['esc']; hm=(d['helper'][1]+.3*d['esc'])/d['esc']
    s2=a*d['keep']*(hi*1000*S*I9+hm*1000*ME*M9)/1000/1-a*30*V/1000-(.1 if p[0]=='s' else .4)
    print('part 2: %.1f K of %.1f K operators at %.0f instructions and %.2f mispredictions: saves %.2f'%(a,d['esc'],hi*1000,hm,s2))
    dm=(d['walk'][1]-d['bulk'][1])*n; di=(d['bulk'][0]-d['walk'][0])*n
    s3a=dm*M9*ME-((d['bulk'][0]-1.08)*V-(d['walk'][0]-1.08)*S)*n*I9; s3b=d['serial3'][0]*I9*S+d['serial3'][1]*M9*ME
    print('part 3: control %.2f, declarations, names and frames %.2f'%(s3a,s3b))
    tot=sum(r[2] for r in d['rows'].values())+d['kernel'][0]+c
    des=tot-(c-new)-s2-s3a-s3b+d['kernel'][1]
    print('today %.1f, design %.1f; bodies %.1f'%(tot,des,new-s2-s3a-s3b), ' without part 1: nothing of 1 and 2; without 2 %.1f, without 3 %.1f, without 4 %.1f, only part 1 %.1f'%(des+s2,des+s3a+s3b,des-d['kernel'][1],tot-(c-new)))
    for k,(ri,rm,rc) in d['rows'].items(): print('%-20s %5.1f instr/token %6.1f mis/Ktoken, waits and rest %5.1f, %5.1f'%(k,ri*I9*1000/d['tok'],rm*M9*1000/d['tok'],rc-ri*I9*S-rm*M9*M,rc))
    bi=vi+si-a*d['keep']*hi*I9+a*.03-d['serial3'][0]*I9+di*I9; bm=mi-a*d['keep']*hm*M9-dm*M9-d['serial3'][1]*M9
    print('bodies today per token %.1f / %.1f; design %.1f M %.0f K -> %.1f / %.1f'%(i*I9*1000/d['tok'],m*M9*1000/d['tok'],bi,bm,bi*1000/d['tok'],bm*1000/d['tok']))
    # The design's rows of the bodies
    R=[]
    def row(k,instr,mi_,w,price): R.append((k,instr,mi_,w,instr*price+mi_*ME/1+w))
    row('rounds and kernels (1)',(d['chain'][0]*n+d['mops']*.0234)*I9,d['chain'][1]*n*M9,d['chunks']*860*8/1e6,V)
    row('second kernels (2)',a*.03+(.1/.19 if p[0]=='s' else .4/.19)*0,(.1 if p[0]=='s' else .4)/ME,0,V)
    row("operators by today's functions",d['esc']*hi*I9-a*d['keep']*hi*I9,d['esc']*hm*M9-a*d['keep']*hm*M9,0,S)
    row('jumps and labels (3)',d['bulk'][0]*n*I9,d['bulk'][1]*n*M9,0,V)
    row('names, local declarations, frames (3)',(d['names'][0]*n+d['serial'][0]-d['serial3'][0])*I9,(d['names'][1]*n+d['serial'][1]-d['serial3'][1])*M9,w*si/(i*I9),S)
    R.append(("what the replay counts as bodies and my profile elsewhere",0,0,0,other))
    for k,x,y,w_,cc in R: print('| %s | %.1f / %.3f / %.1f: **%.1f** |'%(k,x*1000/d['tok'],y/d['tok'],w_,cc))
    print('sum of these %.1f'%sum(r[4] for r in R))
