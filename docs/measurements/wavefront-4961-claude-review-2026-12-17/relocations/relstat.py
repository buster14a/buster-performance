# Count .rela.text entries by relocation type and by the target's binding/section, from readelf -W output.
import subprocess, sys, re, collections
for path in sys.argv[1:]:
    secs = {}
    out = subprocess.run(['readelf', '-S', '-W', path], capture_output=True, text=True).stdout
    for line in out.splitlines():
        m = re.match(r'\s*\[\s*(\d+)\]\s+(\S+)\s+(\S+)\s+\S+\s+(\S+)\s+(\S+)', line)
        if m:
            secs[int(m.group(1))] = (m.group(2), int(m.group(5), 16))
    syms = {}
    out = subprocess.run(['readelf', '-s', '-W', path], capture_output=True, text=True).stdout
    for line in out.splitlines():
        m = re.match(r'\s*(\d+):\s+(\S+)\s+(\d+)\s+(\S+)\s+(\S+)\s+(\S+)\s+(\S+)\s*(\S*)', line)
        if m:
            idx = int(m.group(1)); typ = m.group(4); bind = m.group(5); ndx = m.group(7); name = m.group(8)
            syms[idx] = (typ, bind, ndx, name)
    out = subprocess.run(['readelf', '-r', '-W', path], capture_output=True, text=True).stdout
    cur = None
    counts = collections.Counter()
    total = collections.Counter()
    for line in out.splitlines():
        m = re.match(r"Relocation section '(\S+)'", line)
        if m:
            cur = m.group(1); continue
        m = re.match(r'\s*([0-9a-f]+)\s+([0-9a-f]+)\s+(R_X86_64_\S+)\s+([0-9a-f]+)\s+(.*)$', line)
        if m and cur:
            info = int(m.group(2), 16); symidx = info >> 32; rtype = m.group(3)
            typ, bind, ndx, name = syms.get(symidx, ('?', '?', '?', '?'))
            if ndx.isdigit():
                tsec = secs.get(int(ndx), ('?', 0))[0]
            else:
                tsec = ndx
            key = (cur, rtype, bind, tsec)
            counts[key] += 1
            total[cur] += 1
    text_size = [v[1] for k, v in secs.items() if v[0] == '.text'][0]
    rela_size = [v[1] for k, v in secs.items() if v[0] == '.rela.text'][0]
    print(f'== {path}: .text {text_size} B, .rela.text {rela_size} B ({rela_size // 24} entries)')
    for key, n in sorted(counts.items(), key=lambda kv: -kv[1]):
        print(f'  {key[0]:12s} {key[1]:16s} {key[2]:7s} {key[3]:8s} {n:7d} {100.0 * n / total[key[0]]:5.1f}%')
    local_text = sum(n for k, n in counts.items() if k[0] == '.rela.text' and k[2] == 'LOCAL' and k[3] == '.text' and k[1] in ('R_X86_64_PLT32', 'R_X86_64_PC32'))
    print(f'  resolvable at write time (PC32/PLT32 to a LOCAL .text symbol): {local_text} of {total[".rela.text"]} = {100.0 * local_text / max(1, total[".rela.text"]):.1f}%')
