# mutlayer.py COUNT SEED: plants one random mistake at a time in the AVX2 layer; `wf_equiv layer` must not prove all of it
import random,re,subprocess,sys,os,shutil
from concurrent.futures import ThreadPoolExecutor
S="/tmp/claude-0/s/784911910304/scratchpad"; src=open(S+"/t/v3/host_isa.h").read(); D="/dev/shm/ml"; os.makedirs(D,exist_ok=True)
start=src.index("BUSTER_ISA_INLINE __m256i buster_isa_lo256"); end=src.index("#define _mm512_kand buster_isa_mm512_kand")
R=random.Random(int(sys.argv[2]))
rules=[(r'\blo256\b',lambda m:"hi256"),(r'\bhi256\b',lambda m:"lo256"),(r'\b_mm256_and_si256\b',lambda m:"_mm256_or_si256"),(r'\b_mm256_or_si256\b',lambda m:"_mm256_and_si256"),(r'\b_mm256_xor_si256\b',lambda m:"_mm256_or_si256"),
 (r'\b_mm256_cmpeq_epi8\b',lambda m:"_mm256_cmpeq_epi16"),(r'\b_mm256_cmpgt_epi32\b',lambda m:"_mm256_cmpeq_epi32"),(r'\b_mm256_max_epu8\b',lambda m:"_mm256_min_epu8"),(r'\b_mm256_min_epu8\b',lambda m:"_mm256_max_epu8"),
 (r'0x[0-9A-Fa-f]{2,}u?',lambda m:hex(int(m.group(0).rstrip("u"),16)^(1<<R.randrange(max(1,int(m.group(0).rstrip("u"),16).bit_length()))))+("u" if m.group(0).endswith("u") else "")),
 (r'(?<![\w.])(\d+)u\b',lambda m:str(int(m.group(1))+R.choice([1,2,4,-1]) if int(m.group(1)) else 1)+"u"),(r'(?<![\w.])(\d+)(?=[,)])',lambda m:str(max(0,int(m.group(1))+R.choice([1,-1,8]))),),
 (r' \+ ',lambda m:" - "),(r' & ',lambda m:" | "),(r' \| ',lambda m:" & "),(r' << ',lambda m:" >> "),(r'== ',lambda m:"!= "),(r'\bif \(k != ',lambda m:"if (k == "),(r'\(a, b\)',lambda m:"(b, a)"),(r'~',lambda m:""),(r'_epu(\d+)',lambda m:"_epi"+m.group(1)),(r'_epi32\(',lambda m:"_epi64(")]
def make(n):
    for _ in range(100):
        pat,f=R.choice(rules); body=src[start:end]; ms=list(re.finditer(pat,body))
        if not ms: continue
        m=R.choice(ms); new=f(m)
        if new==m.group(0): continue
        fn=re.findall(r'(buster_isa_\w+)\s*\(',body[:m.start()][body[:m.start()].rfind("BUSTER_ISA_INLINE"):])[:1]
        line=body[body.rfind("\n",0,m.start())+1:body.find("\n",m.start())].strip()
        return n,src[:start]+body[:m.start()]+new+body[m.end():]+src[end:],f"{fn[0] if fn else '?'}: {m.group(0)} -> {new} in: {line[:90]}"
def one(x):
    n,text,what=x; d=f"{D}/{n}"; os.makedirs(d,exist_ok=True); open(d+"/host_isa.h","w").write(text)
    try: r=subprocess.run([S+"/bin/wf_vec17","layer","--jobs","1",d+"/host_isa.h"],capture_output=True,text=True,timeout=400)
    except subprocess.TimeoutExpired: return what,"noticed","too slow"
    shutil.rmtree(d)
    rows=[l for l in r.stdout.splitlines() if "\tsecond\t" in l]
    if any("refused" in l for l in rows) or r.returncode==2: return what,"no code",(rows or [r.stderr])[0][:100]
    kinds={}
    for l in rows: k=l.split("\t")[3]; kinds[k]=kinds.get(k,0)+1
    return what,"noticed" if r.returncode==1 else "PROVED",str(kinds)
todo=[make(i) for i in range(int(sys.argv[1]))]
c={}
with ThreadPoolExecutor(int(os.environ.get("J","4"))) as p:
    for what,v,why in p.map(one,todo):
        c[v]=c.get(v,0)+1; print(f"{v:8} {why:60} {what}",flush=True)
print(c)
