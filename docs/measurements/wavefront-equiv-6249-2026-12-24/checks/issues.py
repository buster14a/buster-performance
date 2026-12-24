import json,subprocess,re,os,sys
from concurrent.futures import ThreadPoolExecutor
S="/tmp/claude-0/s/784911910304/scratchpad"
WRONG=[5607,5741,5839,5851,5852,5853,5996,6011,6065,6077,6088,6139,6206,6221,6224,6227]
ALONE=[5754,5784,6006,6079,6109,6148,6168,6169,6177,6197,6212,6220]
MISSED=[6060,6225,5758,5760,5901,6028,6056,6100,6181,6183,6186,6196,6230]
def body(n):
    f=f"{S}/issues/{n}.json"
    if not os.path.exists(f):
        r=subprocess.run(["gh","api",f"repos/buster14a/buster/issues/{n}"],capture_output=True,text=True); open(f,"w").write(r.stdout)
    return json.load(open(f))
def blocks(b): return re.findall(r"```c\n(.*?)```",b.replace("\r",""),re.S)
if __name__=="__main__":
    with ThreadPoolExecutor(8) as ex: D=dict(zip(WRONG+ALONE+MISSED,ex.map(body,WRONG+ALONE+MISSED)))
    lst=open(S+"/lists/issues.tsv","w"); k=0
    for n in WRONG+ALONE+MISSED:
        for i,b in enumerate(blocks(D[n]["body"])):
            if not re.search(r"\w+\s*\([^;{]*\)[^;{]*\{",b) and "=" not in b: continue
            p=f"{S}/issues/{n}_{i}.c"
            inc="".join(f"#include <{h}.h>\n" for h in ("stddef","stdint","stdarg","stdbool")) if "#include" not in b else ""
            open(p,"w").write(inc+b); lst.write(f"{n}/{i}\t{p}\n"); k+=1
    lst.close(); print(len(D),"issues,",k,"snippets")
