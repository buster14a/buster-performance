# Ranks the functions that the #5230/#5250 gate's classify_buckets.py puts in group 4 ("cold C17 escapes kept":
# every function outside its three named sets) by their IBS Op sample share of FUNC_BODY.
# usage: python3 cold_ops.py GATE_PARTB_DIR   (docs/measurements/wavefront-5230-5250-lbr-gate-2026-12-17/partB)
import ast, csv, sys
d = sys.argv[1]
tree = ast.parse(open(d + '/classify_buckets.py').read())
sets = {}
for node in ast.walk(tree):
    if isinstance(node, ast.Assign) and len(node.targets) == 1 and isinstance(node.targets[0], ast.Name):
        if node.targets[0].id in ('HOT_CORE_REPLACED', 'WARM_HELPERS_REPLACED', 'BUCKET_B_SLOW_FUNCS'):
            v = node.value.args[0] if isinstance(node.value, ast.Call) else node.value
            sets[node.targets[0].id] = set(ast.literal_eval(v))
known = set().union(*sets.values())
for unit in ('raddbg', 'sqlite3'):
    rows = list(csv.DictReader(open(d + '/' + unit + '_fb_funcs.tsv'), delimiter='\t'))
    tot = sum(int(r['ibs_uops']) for r in rows)
    g4 = sorted((r for r in rows if r['sym'] not in known), key=lambda r: -int(r['ibs_uops']))
    s4 = sum(int(r['ibs_uops']) for r in g4)
    print('%s: FUNC_BODY IBS op samples %d, group 4 %d (%.1f%%)' % (unit, tot, s4, 100.0 * s4 / tot))
    acc = 0
    for r in g4[:15]:
        acc += int(r['ibs_uops'])
        print('  %-40s ops %5.2f%%  IBS misp %3s  IBSF IcMiss %3s  %6s B  %s' % (r['sym'][:40], 100.0 * int(r['ibs_uops']) / tot, r['ibs_misp'], r['ibsf_ic'], r['size_B'], r['src']))
    print('  first 15: %.1f%% of FUNC_BODY ops' % (100.0 * acc / tot))
