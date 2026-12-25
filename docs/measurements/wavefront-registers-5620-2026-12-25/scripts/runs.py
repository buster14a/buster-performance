# runs.py VERSION...: measured instructions, loads and stores of each version against today's, by program. All from callgrind.
import re, os, sys
P = ['lua.arithmetic', 'lua.calls', 'lua.closures', 'lua.strings', 'lua.tables', 'st', 'rad', 'link']
def tot(d, p):
    f = d + '/cg.' + p + '.1'
    for l in open(f):
        if l.startswith('totals:'): return [int(x) for x in l.split()[1:4]]
def out(d, p):
    t = [l for l in open(d + '/cg.' + p + '.1.txt', errors='replace') if 'TOTAL' not in l and not re.search(r'\.[0-9]{3}s$', l.rstrip('\n'))]; return hash(''.join(t))
base = sys.argv[1]; prev = None
if __name__ == '__main__': print('%-16s' % 'instructions', *['%8s' % p.replace('lua.', '')[:8] for p in P], '%8s' % 'Lua')
for v in sys.argv[1:] if __name__ == '__main__' else []:
    r = {p: tot(v, p) for p in P if os.path.exists(v + '/cg.' + p + '.1')}
    if prev is None: prev = b = r; print('%-16s' % v, *['%7.1fM' % (r[p][0] / 1e6) for p in P]); continue
    same = all(out(v, p) == out(base, p) for p in r if p not in ('link',))
    lua = [p for p in P if p.startswith('lua.') and p in r]
    row = ['%+7.2f%%' % (100 * (r[p][0] / b[p][0] - 1)) if p in r else '      -' for p in P]
    l = 100 * (sum(r[p][0] for p in lua) / sum(b[p][0] for p in lua) - 1) if lua else 0
    print('%-16s' % v, *row, '%+7.2f%%' % l, '' if same else 'OUTPUT DIFFERS')
    if os.environ.get('MEM'): print('%16s' % 'loads/stores', *['%+4.1f%+4.1f' % (100 * (r[p][1] / b[p][1] - 1), 100 * (r[p][2] / b[p][2] - 1)) if p in r else '' for p in P])
