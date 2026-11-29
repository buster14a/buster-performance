# table.py LOG: the dispatch program's counts by stream from run-sorted.sh's log, less the empty stream's (the
# process's own), a token: a line a program, round and stream.
import re, sys
tokens = {'all': 562198, 'once': 285383, 'repeated': 276815}
cur = None; rows = {}; seen = {}
for l in open(sys.argv[1]):
    m = re.match(r'== (\S+) (\S+)', l)
    if m:
        key = (m.group(1), m.group(2)); seen[key] = seen.get(key, 0) + 1; cur = key + (seen[key],); rows[cur] = {}
        continue
    m = re.match(r'\s*([\d,]+)\s+(cycles|instructions|branches|branch-misses):u', l)
    if m and cur: rows[cur][m.group(2)] = int(m.group(1).replace(',', ''))
for (prog, stream, rnd), v in rows.items():
    if stream == 'empty' or len(v) < 4: continue
    e = rows.get((prog, 'empty', rnd))
    if not e or len(e) < 4: continue
    n = tokens[stream.split('-')[0]]
    print('%-12s round %d %-18s %7d tokens: %6.3f mispredicted a token, %5.2f cycles a token, %5.2f instructions a token (%d mispredicted, %d cycles over the empty stream\'s)'
          % (prog, rnd, stream, n, (v['branch-misses'] - e['branch-misses']) / n, (v['cycles'] - e['cycles']) / n, (v['instructions'] - e['instructions']) / n, v['branch-misses'] - e['branch-misses'], v['cycles'] - e['cycles']))
