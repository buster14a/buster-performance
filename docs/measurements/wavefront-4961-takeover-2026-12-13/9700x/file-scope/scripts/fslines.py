#!/usr/bin/env python3
# usage: fslines.py PERF_SCRIPT_TXT BINARY : FILE_SCOPE samples (innermost stage entry wf_lower_tile) by source line
import sys, collections, subprocess
path, binary = sys.argv[1], sys.argv[2]
entries = {'wf_lower_function': 'FUNC_BODY', 'wf_lower_tile': 'FILE_SCOPE'}
ips = collections.Counter(); total = 0; fs = 0
period = 0; frames = []
def flush():
    global total, fs
    if not frames: return
    total += period
    for f in frames:
        if f[1] in entries:
            if entries[f[1]] == 'FILE_SCOPE':
                fs += period
                ips[(frames[0][0], frames[0][1])] += period
            return
for line in open(path):
    if not line.strip():
        flush(); period = 0; frames = []; continue
    if not line.startswith('\t'):
        flush(); frames = []
        try: period = int(line.split()[-1])
        except: period = 0
        continue
    parts = line.split()
    frames.append((parts[0], parts[1].split('+')[0] if len(parts) > 1 else '?'))
flush()
uniq = sorted(set(ip for ip, _ in ips))
res = subprocess.run(['addr2line', '-e', binary, '-a'] + ['0x' + u for u in uniq], capture_output=True, text=True).stdout.split('\n')
loc = {}
i = 0
while i + 1 < len(res):
    a = res[i].strip(); l = res[i + 1].strip()
    loc[a.lstrip('0x').lstrip('0') or '0'] = l.split('/')[-1].split(' ')[0]
    i += 2
byline = collections.Counter()
for (ip, sym), v in ips.items():
    key = (sym, loc.get(ip.lstrip('0') or '0', '?'))
    byline[key] += v
print(f'FILE_SCOPE {fs} of {total} ({100.0*fs/total:.2f}%)')
for (sym, l), v in byline.most_common(45):
    print(f'{100.0*v/fs:6.2f}%  {sym:34s} {l}')
