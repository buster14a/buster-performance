# For PC32/PLT32 relocations against LOCAL .text symbols: how many targets lie before the call site (resolvable at encode time) vs after.
import subprocess, sys, re
for path in sys.argv[1:]:
    syms = {}
    out = subprocess.run(['readelf', '-s', '-W', path], capture_output=True, text=True).stdout
    for line in out.splitlines():
        m = re.match(r'\s*(\d+):\s+([0-9a-f]+)\s+(\d+)\s+(\S+)\s+(\S+)\s+(\S+)\s+(\S+)\s*(\S*)', line)
        if m:
            syms[int(m.group(1))] = (int(m.group(2), 16), m.group(4), m.group(5), m.group(7), m.group(8))
    secs = {}
    out = subprocess.run(['readelf', '-S', '-W', path], capture_output=True, text=True).stdout
    for line in out.splitlines():
        m = re.match(r'\s*\[\s*(\d+)\]\s+(\S+)', line)
        if m:
            secs[m.group(1)] = m.group(2)
    out = subprocess.run(['readelf', '-r', '-W', path], capture_output=True, text=True).stdout
    cur = None; back = fwd = 0; ext = 0; total = 0
    for line in out.splitlines():
        m = re.match(r"Relocation section '(\S+)'", line)
        if m:
            cur = m.group(1); continue
        m = re.match(r'\s*([0-9a-f]+)\s+([0-9a-f]+)\s+(R_X86_64_\S+)', line)
        if m and cur == '.rela.text':
            total += 1
            off = int(m.group(1), 16); idx = int(m.group(2), 16) >> 32; rt = m.group(3)
            val, typ, bind, ndx, name = syms[idx]
            if rt in ('R_X86_64_PLT32', 'R_X86_64_PC32') and bind == 'LOCAL' and secs.get(ndx) == '.text':
                if val <= off: back += 1
                else: fwd += 1
    print(f'{path}: .rela.text {total}; local .text targets before the site {back}, after it {fwd}')
