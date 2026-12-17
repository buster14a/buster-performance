# Function size distribution of an object's .text (from FUNC symbols), and how many small functions share
# identical machine code once relocated fields are masked (a proxy for "same skeleton, same types").
import subprocess, sys, re, collections
path = sys.argv[1]
secs = {}
out = subprocess.run(['readelf', '-S', '-W', path], capture_output=True, text=True).stdout
for line in out.splitlines():
    m = re.match(r'\s*\[\s*(\d+)\]\s+(\S+)\s+(\S+)\s+\S+\s+(\S+)\s+(\S+)', line)
    if m:
        secs[m.group(2)] = (int(m.group(1)), int(m.group(4), 16), int(m.group(5), 16))
tidx, toff, tsize = secs['.text']
data = open(path, 'rb').read()
text = bytearray(data[toff:toff + tsize])
out = subprocess.run(['readelf', '-r', '-W', path], capture_output=True, text=True).stdout
cur = None
for line in out.splitlines():
    m = re.match(r"Relocation section '(\S+)'", line)
    if m:
        cur = m.group(1); continue
    m = re.match(r'\s*([0-9a-f]+)\s+([0-9a-f]+)\s+(R_X86_64_\S+)', line)
    if m and cur == '.rela.text':
        o = int(m.group(1), 16)
        text[o:o + 4] = b'\xee\xee\xee\xee'
funcs = []
out = subprocess.run(['readelf', '-s', '-W', path], capture_output=True, text=True).stdout
for line in out.splitlines():
    m = re.match(r'\s*\d+:\s+([0-9a-f]+)\s+(\d+)\s+FUNC\s+\S+\s+\S+\s+(\S+)', line)
    if m and m.group(3) == str(tidx):
        funcs.append((int(m.group(1), 16), int(m.group(2))))
funcs = sorted(set(funcs))
total = sum(s for _, s in funcs)
print(f'{path}: {len(funcs)} functions, {total} bytes in sized functions of {tsize} .text bytes')
for lim in (32, 64, 128, 256, 512):
    sel = [s for _, s in funcs if s <= lim]
    print(f'  <= {lim:4d} B: {len(sel):5d} functions ({100.0 * len(sel) / len(funcs):5.1f}%), {sum(sel):8d} B ({100.0 * sum(sel) / total:5.1f}% of function bytes)')
for lim in (128, 256):
    groups = collections.Counter(bytes(text[a:a + s]) for a, s in funcs if s <= lim)
    in8 = sum(n for n in groups.values() if n >= 8)
    in4 = sum(n for n in groups.values() if n >= 4)
    in2 = sum(n for n in groups.values() if n >= 2)
    b8 = sum(len(k) * n for k, n in groups.items() if n >= 8)
    print(f'  <= {lim} B with identical masked code: in groups of >=2: {in2}, >=4: {in4}, >=8: {in8} functions ({b8} B, {100.0 * b8 / total:.2f}% of function bytes)')
