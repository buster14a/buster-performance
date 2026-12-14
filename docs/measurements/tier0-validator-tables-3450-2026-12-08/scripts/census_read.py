# census_read.py DIR: the validated functions' routes, by compile route, from the census lines (census_patch.py).
import sys, glob, os, collections
d = sys.argv[1]
def rows(path):
    out = []
    for line in open(path):
        w = line.split()
        if not w or w[0] != 'F': continue
        out.append({w[i]: int(w[i + 1]) for i in range(1, len(w), 2)})
    return out
for route in ('default', 'no-tape', 'tier1'):
    fs = []
    for corpus in ('sqlite', 'lua', 'musl'):
        p = os.path.join(d, f'{route}-{corpus}.txt')
        if os.path.exists(p):
            for r in rows(p):
                r['corpus'] = corpus
                fs.append(r)
    print(f'## {route}: {len(fs)} validations, {sum(f["count"] for f in fs)} entries')
    def show(name, sel):
        s = [f for f in fs if sel(f)]
        by = collections.Counter(f['corpus'] for f in s)
        print(f'  {name:58s} {len(s):6d} functions {sum(f["count"] for f in s):9d} entries  ({", ".join(f"{k} {v}" for k, v in sorted(by.items()))})')
        return s
    show('segments or volatiles (stripped copy)', lambda f: f['segments'])
    acc = show('taken by the vector path', lambda f: f['accepted'])
    show('left to the scalar entries, valid', lambda f: not f['accepted'] and f['valid'])
    show('left to the scalar entries, refused', lambda f: not f['accepted'] and not f['valid'])
    left = [f for f in fs if not f['accepted']]
    show('  left: vectors', lambda f: not f['accepted'] and f['vectors'])
    show('  left: masks', lambda f: not f['accepted'] and f['masks'])
    show('  left: tail calls (call_tails)', lambda f: not f['accepted'] and f['tails'])
    show('  left: no vectors, an X86 entry first', lambda f: not f['accepted'] and not f['vectors'] and f['first_kind'] == 0 and False)
    kinds = collections.Counter((f['vectors'], f['masks'], f['tails'], f['first_kind'], f['first_class'], f['x86'] != 0, f['vclass'] != 0, f['most_operands'] > 64) for f in left)
    for k, v in sorted(kinds.items(), key=lambda kv: -kv[1]):
        print(f'    vectors {k[0]} masks {k[1]} tails {k[2]} first odd kind {k[3]} class {k[4]} x86 {k[5]} vclass {k[6]} >64 operands {k[7]}: {v}')
    plain = lambda f: not (f['sizes'] or f['result_objects'] or f['incoming'] or f['result_size'] or f['memory'] or f['vconst'] or f['operations'])
    show('taken, plain tables', lambda f: f['accepted'] and plain(f))
    np = show('taken, not plain (the scalar helpers)', lambda f: f['accepted'] and not plain(f))
    show('  argument_sizes column', lambda f: f['accepted'] and f['sizes'])
    show('    with an aggregate argument', lambda f: f['accepted'] and f['aggregates'])
    show('  call_result_objects column', lambda f: f['accepted'] and f['result_objects'])
    show('    with a call into an object', lambda f: f['accepted'] and f['result_object_calls'])
    show('  incoming variadic area', lambda f: f['accepted'] and f['incoming'])
    show('  aggregate result in registers (result_size)', lambda f: f['accepted'] and f['result_size'])
    show('  result through a hidden pointer', lambda f: f['accepted'] and f['memory'])
    show('  vector constants', lambda f: f['accepted'] and f['vconst'])
    show('  operations', lambda f: f['accepted'] and f['operations'])
    show('  only for the columns (no aggregate, object call, incoming, result)', lambda f: f['accepted'] and not plain(f) and not (f['aggregates'] or f['result_object_calls'] or f['incoming'] or f['result_size'] or f['memory'] or f['vconst'] or f['operations']))
    if np:
        for key in ('count', 'locals', 'parameters', 'calls', 'arguments', 'aggregates', 'objects', 'result_object_calls'):
            v = sorted(f[key] for f in np)
            print(f'    not plain, {key:20s} total {sum(v):8d} median {v[len(v)//2]:5d} p90 {v[len(v)*9//10]:5d} max {v[-1]:6d}')
    if acc:
        for key in ('count', 'locals', 'parameters', 'calls', 'arguments'):
            v = sorted(f[key] for f in acc)
            print(f'    taken, {key:24s} total {sum(v):8d} median {v[len(v)//2]:5d} p90 {v[len(v)*9//10]:5d} max {v[-1]:6d}')
