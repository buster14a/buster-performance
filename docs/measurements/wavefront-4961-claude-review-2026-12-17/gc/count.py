# count.py OBJECT GC_LOG: function sections in OBJECT, and those the link's --print-gc-sections log removed.
import re, subprocess, sys
obj, log = sys.argv[1], sys.argv[2]
sizes = {}
out = subprocess.run(['llvm-readelf', '-S', '-W', obj], capture_output=True, text=True).stdout
for line in out.splitlines():
    m = re.search(r'\]\s+(\.text\.\S+)\s+\S+\s+[0-9a-f]+\s+[0-9a-f]+\s+([0-9a-f]+)', line)
    if m:
        sizes[m.group(1)] = int(m.group(2), 16)
name = obj.split('/')[-1]
removed = [l.split("section '")[1].split("'")[0] for l in open(log) if "removing unused section '.text" in l and name in l]
print(f"{name}: {len(sizes)} function sections, {sum(sizes.values())} bytes; removed {len(removed)} sections, {sum(sizes.get(r, 0) for r in removed)} bytes")
