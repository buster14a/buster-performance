#!/usr/bin/env python3
# usage: stagechains.py PERF_SCRIPT_TXT [DEPTH] : WANT-stage samples by call chain from the stage entry down (DEPTH frames)
import sys, collections, os
path = sys.argv[1]; depth = int(sys.argv[2]) if len(sys.argv) > 2 else 4
entries = {'wf_lower_function': 'FUNC_BODY', 'wf_lower_tile': 'FILE_SCOPE', 'wf_pp_expand_tile': 'PP', 'wf_pp_expand_tile_slow_cold': 'PP', 'wf_pp_expand_tile_phase2_cold': 'PP', 'wf_lex_tile': 'LEX', 'wf_intern_tile': 'INTERN', 'wf_hdr_apply_replay_cold': 'PP', 'wf_hdr_cont_advance_cold': 'PP'}
WANT = os.environ.get('STAGE', 'PP')
chains = collections.Counter(); incl = collections.Counter(); total = 0; fs = 0
period = 0; frames = []
def flush():
    global total, fs
    if not frames: return
    total += period
    for i, f in enumerate(frames):
        if f in entries:
            if entries[f] == WANT:
                fs += period
                down = list(reversed(frames[:i + 1]))
                chains[' > '.join(down[:depth])] += period
                for g in set(down[1:]): incl[g] += period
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
    frames.append(parts[1].split('+')[0] if len(parts) > 1 else '?')
flush()
print(f'{WANT} {fs} of {total}')
print('inclusive by function (below the entry):')
for f, v in incl.most_common(45): print(f'{100.0*v/fs:6.2f}%  {f}')
print(f'chains (first {depth} frames from the entry):')
for c, v in chains.most_common(50): print(f'{100.0*v/fs:6.2f}%  {c}')
