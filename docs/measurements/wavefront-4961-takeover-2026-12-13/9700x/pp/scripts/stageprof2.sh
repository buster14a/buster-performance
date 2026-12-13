#!/usr/bin/env bash
# usage: fsprof.sh TREE OUT [EVENT] : builds the --perf-stages driver from TREE with frame pointers, records EVENT
# (default cycles:u) with call chains on sqlite3.c, and attributes every sample to the stage of its innermost stage entry
# (wf_lower_function: FUNC_BODY, wf_lower_tile: FILE_SCOPE, ...); prints FILE_SCOPE's samples by leaf function and by
# the direct callee of wf_lower_tile
set -euo pipefail
tree="$1"; out=$(realpath -m "$2"); ev="${3:-cycles:u}"
CC=$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang
C=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
mkdir -p "$out"
S=/dev/shm/wffs-keep-$(basename "$out")-${ev//[:\/]/_}; rm -rf "$S"; mkdir -p "$S"
(cd "$tree" && $CC -O3 -g -march=znver5 -fno-strict-aliasing -fno-omit-frame-pointer -mno-omit-leaf-frame-pointer -fno-pie -no-pie -Isrc \
  tools/wavefront/wf_driver.c -o "$S/buster-wf" -lm)
taskset -c 2 perf record -q -e "$ev" -c "${PERIOD:-10007}" --call-graph fp -o "$S/p.data" -- "$S/buster-wf" --perf-stages "${REPS:-3}" \
  "$C/sqlite/sqlite3.c" "$S/x.o" -w "-I$C/sqlite" > /dev/null 2>&1
perf script -i "$S/p.data" -F period,ip,sym,dso 2> /dev/null > "$S/p.txt"; head -40 "$S/p.txt" > "$out/perf-script-head.txt"
python3 - "$S/p.txt" "$out" "$ev" <<'EOF'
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
EOF
