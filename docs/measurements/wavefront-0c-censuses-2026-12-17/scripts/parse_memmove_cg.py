import sys, collections

cur_p = 0
cur_frames = []
by_caller = collections.defaultdict(int)
by_sym = collections.defaultdict(int)
tot_p = 0
mm_p = 0
mm_n = 0

def flush():
    global tot_p, mm_p, mm_n
    if not cur_frames:
        return
    tot_p += cur_p
    top = cur_frames[0]
    by_sym[top] += cur_p
    if top in ('memmove', 'memcpy'):
        mm_p += cur_p
        mm_n += 1
        caller = cur_frames[1] if len(cur_frames) > 1 else '<unknown>'
        by_caller[caller] += cur_p

for line in sys.stdin:
    if line.startswith('\t'):
        parts = line.strip().split()
        sym = parts[1].split('+')[0] if len(parts) > 1 else '<unknown>'
        cur_frames.append(sym)
    elif line.strip():
        flush()
        cur_frames = []
        toks = line.strip().split()
        try:
            cur_p = int(toks[0])
        except Exception:
            cur_p = 0
    else:
        flush()
        cur_frames = []
        cur_p = 0
flush()

print(f"total_period={tot_p} memmove_period={mm_p} ({100.0*mm_p/max(1,tot_p):.3f}%) memmove_samples={mm_n}")
for k, p in sorted(by_caller.items(), key=lambda kv: -kv[1])[:30]:
    print(f"  {100.0*p/max(1,mm_p):6.2f}% of memmove ({100.0*p/max(1,tot_p):5.3f}% of total)  period={p:12d}  {k}")
