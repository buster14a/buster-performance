import sys,re,glob,statistics
# modes.py GATE BASE HEAD: the all-plain row's runs by each side, split at 14 ns a block: the row reads about 11.7 or
# about 17 ns a block from one run to the next by either build, so each side's runs are compared within a mode.
gate,base,head=sys.argv[1:4]
for side in (base,head):
    v=[]
    for f in sorted(glob.glob(f"{gate}/{side}*-*.txt")):
        if not re.search(rf"/{side}(s\d+)?-\d+\.txt$",f): continue
        for line in open(f):
            m=re.match(r"\s+(references, .*?)\s+([\d.]+) ns a block \(sum",line)
            if m and re.sub(r"\s+"," ",m.group(1)).endswith("thread-local 0 a block, every block"):
                v.append(float(m.group(2)))
    fast=sorted(x for x in v if x<14); slow=sorted(x for x in v if x>=14)
    f=lambda a: "%d runs, median %.3f (%.3f-%.3f)"%(len(a),statistics.median(a),a[0],a[-1]) if a else "0 runs"
    print(f"{gate} {side}: under 14 ns: {f(fast)}; above: {f(slow)}")
