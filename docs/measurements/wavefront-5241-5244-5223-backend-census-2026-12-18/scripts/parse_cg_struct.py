
import sys
rec = []
tot = 0
st_callers = {}
def flush(r):
    global tot
    if not r: return
    hdr = r[0]
    if "buster-wf-cc" not in hdr: return
    tot += 1
    frames = [ln.strip() for ln in r[1:] if ln.strip()]
    if not frames: return
    leaf = frames[0]
    if "wf_structure_tile" in leaf or "wf_structure_tail_cold" in leaf:
        caller = "UNKNOWN"
        for fr in frames[1:]:
            if "wf_structure_tile" not in fr and "wf_structure_tail_cold" not in fr:
                caller = fr
                break
        key = ("tail" if "tail_cold" in leaf else "main") + " <- " + caller
        st_callers[key] = st_callers.get(key, 0) + 1
for line in sys.stdin:
    if not line.strip():
        flush(rec)
        rec = []
    else:
        rec.append(line)
flush(rec)
print(f"TOTAL_SAMPLES\t{tot}")
for k, v in sorted(st_callers.items(), key=lambda kv: -kv[1]):
    print(f"{v}\t{k}")

