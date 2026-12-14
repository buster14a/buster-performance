# nop.py IN OUT FUNC...: replace each push, pop and vzeroupper in the named functions with NOPs of the same length.
import sys, subprocess, re
src, dst, funcs = sys.argv[1], sys.argv[2], sys.argv[3:]
data = bytearray(open(src, 'rb').read())
sections = subprocess.check_output(['readelf', '-SW', src], text=True)
text_off = None
for line in sections.splitlines():
    m = re.search(r'\]\s+\.text\s+\S+\s+[0-9a-f]+\s+([0-9a-f]+)', line)
    if m: text_off = int(m.group(1), 16)
dis = subprocess.check_output(['objdump', '-d', '-M', 'intel', src], text=True)
cur = None; count = 0
for line in dis.splitlines():
    m = re.match(r'[0-9a-f]+ <(\w+)>:', line)
    if m: cur = m.group(1); continue
    m = re.match(r'\s+([0-9a-f]+):\s+((?:[0-9a-f]{2} )+)\s*(\S+)', line)
    if m and cur in funcs and m.group(3) in ('push', 'pop', 'vzeroupper'):
        addr = int(m.group(1), 16); n = len(m.group(2).split())
        for i in range(n): data[text_off + addr + i] = 0x90
        count += 1
open(dst, 'wb').write(data)
print('patched', count, 'instructions')
