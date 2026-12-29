import re,sys
N='sqlite_g-default synth_o-default synth_g-default buster_self-default synthcpp_o-default synthcpp_g-default text-synth_o text-buster_self text-synthcpp_g fde-synth_o fde-buster_self letter-synth_o letter-buster_self letter-synthcpp_g shared-synth_o shared-synthcpp_g grown-synth_o grown-synthcpp_g'.split()
R=[]
for l in open(sys.argv[1]):
    m=re.search(r'^\s+(\S+)\s+(\d+) cells.*equal passes ([\d.]+) in\s+(\d+) s \| 1% passes ([\d.]+), 1.5% ([\d.]+), 2% ([\d.]+), found ([\d.]+) ([\d.]+)',l)
    if m: R.append((m[1],)+tuple(float(m[i]) for i in range(3,10)))
for n,v in (('strict',[r for r in R if r[0] not in N]),('noisy',[r for r in R if r[0] in N])):
    M=lambda i: sum(r[i] for r in v)/len(v); p=1
    for r in v: p*=r[1]
    print(n,len(v),'rows',f"{sum(r[2] for r in v)/60:.1f} min | equal pass {M(1):.4f}, all {p:.3f} | pass at 1% {M(3):.4f} 2% {M(4):.4f} 3% {M(5):.4f} | over at 2% {M(6):.3f} 3% {M(7):.3f}"); print('   worst equal',min((r[1],r[0]) for r in v),' worst pass at limit',max((r[3 if n=='strict' else 4],r[0]) for r in v))
