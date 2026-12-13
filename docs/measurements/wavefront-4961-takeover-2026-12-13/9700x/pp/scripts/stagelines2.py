#!/usr/bin/env python3
# usage: fslines.py PERF_SCRIPT_TXT BINARY : FILE_SCOPE samples (innermost stage entry wf_lower_tile) by source line
import sys, collections, subprocess
path, binary = sys.argv[1], sys.argv[2]
entries = {'wf_lower_function': 'FUNC_BODY', 'wf_lower_tile': 'FILE_SCOPE', 'wf_pp_expand_tile': 'PP', 'wf_pp_expand_tile_slow_cold': 'PP', 'wf_pp_expand_tile_phase2_cold': 'PP', 'wf_lex_tile': 'LEX', 'wf_intern_tile': 'INTERN', 'wf_hdr_apply_replay_cold': 'PP', 'wf_hdr_cont_advance_cold': 'PP'}
import os
WANT = os.environ.get('STAGE', 'FILE_SCOPE')
ips = collections.Counter(); total = 0; fs = 0
period = 0; frames = []
def flush():
    global total, fs
    if not frames: return
    total += period
    for f in frames:
        if f[1] in entries:
            if entries[f[1]] == WANT:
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
res = subprocess.run(['addr2line', '-f', '-e', binary, '-a'] + ['0x' + u for u in uniq], capture_output=True, text=True).stdout.split('\n')
loc = {}; fn = {}
i = 0
while i + 2 < len(res):
    a = res[i].strip(); f = res[i + 1].strip(); l = res[i + 2].strip()
    k = a.lstrip('0x').lstrip('0') or '0'
    loc[k] = l.split('/')[-1].split(' ')[0]; fn[k] = f
    i += 3
byline = collections.Counter(); byfn = collections.Counter()
for (ip, sym), v in ips.items():
    k = ip.lstrip('0') or '0'
    byline[(fn.get(k, sym), loc.get(k, '?'))] += v
    byfn[fn.get(k, sym)] += v
print(f'{WANT} {fs} of {total} ({100.0*fs/total:.2f}%)')
print('by innermost (inlined) function:')
for f, v in byfn.most_common(40):
    print(f'{100.0*v/fs:6.2f}%  {f}')
print('by line (innermost function):')
for (f, l), v in byline.most_common(60):
    print(f'{100.0*v/fs:6.2f}%  {f:40s} {l}')
