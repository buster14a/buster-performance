import sys, collections
path, out, ev = sys.argv[1], sys.argv[2], sys.argv[3]
entries = {'wf_lower_function': 'FUNC_BODY', 'wf_lower_tile': 'FILE_SCOPE', 'wf_pp_expand_tile': 'PP', 'wf_pp_expand_tile_slow_cold': 'PP', 'wf_pp_expand_tile_phase2_cold': 'PP', 'wf_lex_tile': 'LEX', 'wf_intern_tile': 'INTERN', 'wf_hdr_apply_replay_cold': 'PP', 'wf_hdr_cont_advance_cold': 'PP'}
import os
WANT = os.environ.get('STAGE', 'FILE_SCOPE')
other = collections.Counter(); stage_tot = collections.Counter(); leaf = collections.Counter(); child = collections.Counter(); total = 0
def flush(period, frames):
    global total
    if not frames: return
    total += period
    stage = 'OTHER'; idx = None
    for i, f in enumerate(frames):
        if f in entries:
            stage = entries[f]; idx = i; break
    stage_tot[stage] += period
    if stage == 'OTHER':
        other[frames[0]] += period
    if stage == WANT:
        leaf[frames[0]] += period
        child[frames[idx - 1] if idx > 0 else '(self)'] += period
period = 0; frames = []
for line in open(path):
    if not line.strip():
        flush(period, frames); period = 0; frames = []; continue
    if not line.startswith('\t'):
        flush(period, frames); frames = []
        try: period = int(line.split()[-1])
        except: period = 0
        continue
    parts = line.split()
    sym = parts[1].split('+')[0] if len(parts) > 1 else '?'
    frames.append(sym)
flush(period, frames)
with open(out + '/' + WANT.lower() + '-' + ev.replace(':', '_') + '.txt', 'w') as o:
    o.write(f'event {ev}, total {total}\n')
    for s, v in stage_tot.most_common(): o.write(f'stage {s:12s} {v:12d} {100.0*v/total:6.2f}%\n')
    fs = stage_tot[WANT] or 1
    o.write('\n' + WANT + ' by leaf function (self):\n')
    for s, v in leaf.most_common(40): o.write(f'  {100.0*v/fs:6.2f}%  {s}\n')
    o.write('\n' + WANT + ' by direct callee of the stage entry (inclusive):\n')
    for s, v in child.most_common(30): o.write(f'  {100.0*v/fs:6.2f}%  {s}\n')
    ot = stage_tot['OTHER'] or 1
    o.write('\nOTHER by leaf function (self):\n')
    for s, v in other.most_common(15): o.write(f'  {100.0*v/ot:6.2f}%  {s}\n')
print(open(out + '/' + WANT.lower() + '-' + ev.replace(':', '_') + '.txt').read())
