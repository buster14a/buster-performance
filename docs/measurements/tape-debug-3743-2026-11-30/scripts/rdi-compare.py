# rdi-compare.py TAPE.dump CLANG.dump [--all] [--array-counts]: two `radbin --dump` texts of RDI files that
# `radbin --rdi` made of the same unit's program, one built by buster's tape path with -g and one by clang -g -O0.
# What the converter read of each: the procedures, their types, their parameters and locals with their types and
# where they live, the unit's objects, the records' members, and each procedure's lines. Counts first, then every
# difference by kind (the first few of each printed; all of them with --all).
#
# An array's type is spelled without its count unless --array-counts is given: the converter makes one type node of
# all the arrays of one element type, whatever their counts, so the count a dump shows for an array is that of
# whichever such array the converter met first, in clang's program as in the tape path's.
import re, sys, collections, os

ALL = '--all' in sys.argv
ARRAY_COUNTS = '--array-counts' in sys.argv
sys.argv = [a for a in sys.argv if a not in ('--all', '--array-counts')]

def sections(path):
    out = collections.OrderedDict()
    name = None
    for line in open(path, errors='replace'):
        m = re.match(r'^//~ (.*)$', line)
        if m:
            name = m.group(1).strip()
            # (LOCAL VARIABLES is printed twice in a dump; the first is kept.)
            name = name if name not in out else name + ' (again)'
            out[name] = []
        elif name is not None:
            out[name].append(line.rstrip('\n'))
    return out

def types(lines):
    nodes = {}
    idx = None
    for line in lines:
        m = re.match(r'\s*// type\[(\d+)\]', line)
        if m:
            idx = int(m.group(1)); nodes[idx] = {}
            continue
        m = re.match(r"\s+([a-z_]+): (.*)$", line)
        if m and idx is not None:
            nodes[idx][m.group(1)] = m.group(2).strip()
    return nodes

def spell(nodes, idx, depth=0):
    node = nodes.get(idx)
    if node is None or depth > 12:
        return '?'
    kind = node.get('kind', '')
    name = node.get('name', "''").strip("'")
    direct = int(node.get('constructed__direct_type', node.get('user_defined__direct_type', '0')) or 0)
    if kind == 'Alias':
        return name
    if kind in ('Struct', 'Union', 'Enum', 'IncompleteStruct', 'IncompleteUnion', 'IncompleteEnum', 'Class', 'IncompleteClass'):
        return kind.replace('Incomplete', '').lower() + ' ' + (name if name else '{%s bytes}' % node.get('byte_size', '?'))
    if kind == 'Ptr':
        return spell(nodes, direct, depth + 1) + '*'
    if kind == 'Modifier':
        return node.get('flags', '').lower() + ' ' + spell(nodes, direct, depth + 1)
    if kind == 'Array':
        return spell(nodes, direct, depth + 1) + '[' + (node.get('constructed__array_count', '?') if ARRAY_COUNTS else '') + ']'
    if kind == 'Function':
        params = re.match(r'\[(.*?)\]', node.get('constructed__params', '[]'))
        listed = [int(p) for p in params.group(1).split(',') if p.strip()] if params else []
        return spell(nodes, int(node.get('return_type', '0')), depth + 1) + '(' + ', '.join(spell(nodes, p, depth + 1) for p in listed) + ')'
    return kind

def named_blocks(lines, label):
    # 'NAME': // label[N] { key: value ... }
    out = []
    cur = None
    depth = 0
    for line in lines:
        m = re.match(r"\s+'(.*)': // %s\[(\d+)\]" % label, line)
        if m and depth <= 1:
            cur = {'name': m.group(1), 'index': int(m.group(2)), 'fields': {}}
            out.append(cur)
            continue
        if cur is not None:
            m = re.match(r"\s+([a-z_]+): (.*)$", line)
            if m and m.group(1) not in cur['fields']:
                cur['fields'][m.group(1)] = m.group(2).strip()
    return out

def scopes(lines):
    # scope[N] { proc_idx: P // name ; voff_ranges: [a, b) ... }
    out = {}
    idx = None
    for line in lines:
        m = re.match(r'\s*// scope\[(\d+)\]', line)
        if m:
            idx = int(m.group(1)); out[idx] = {}
            continue
        if idx is not None:
            m = re.match(r'\s+proc_idx: (\d+)', line)
            if m: out[idx]['proc'] = int(m.group(1))
            m = re.match(r'\s+voff_ranges: \[(0x[0-9a-f]+), (0x[0-9a-f]+)\)', line)
            if m: out[idx]['range'] = (int(m.group(1), 16), int(m.group(2), 16))
            m = re.match(r'\s+parent_scope_idx: (\d+)', line)
            if m: out[idx]['parent'] = int(m.group(1))
    return out

def udts(lines):
    # By name, each record or enum of that name with its members: a unit has several of one name where functions
    # define types of their own (a `struct Chain` in two functions).
    out = {}
    name = None
    for line in lines:
        m = re.match(r"\s+'(.*)':$", line)
        if m:
            name = m.group(1); out.setdefault(name, []).append([])
            continue
        m = re.match(r"\s+'(.*)': \{ kind: (\w+), type: (\d+), off: (\d+) \}", line)
        if m and name is not None:
            out[name][-1].append((m.group(1), m.group(2), int(m.group(3)), int(m.group(4))))
            continue
        m = re.match(r"\s+'(.*)': (\d+)\s*$", line)
        if m and name is not None:
            out[name][-1].append((m.group(1), 'EnumVal', int(m.group(2)), 0))
    return out

def source_files(lines):
    out = []
    for line in lines:
        m = re.search(r"path: '(.*?)'\s*\}?", line)
        if m is not None and 'file_path_node_idx' in line:
            out.append(os.path.basename(m.group(1).rstrip()))
    return out

def line_rows(lines):
    out = []
    for line in lines:
        m = re.match(r'\s+\{ \[(0x[0-9a-f]+), (0x[0-9a-f]+)\) file: (\d+), line: (\d+) \}', line)
        if m:
            out.append((int(m.group(1), 16), int(m.group(2), 16), int(m.group(3)), int(m.group(4))))
    return out

class Dump:
    def __init__(self, path):
        s = sections(path)
        self.types = types(s['TYPE NODES'])
        self.procedures = named_blocks(s['PROCEDURES'], 'procedures')
        self.locals = named_blocks(s['LOCAL VARIABLES'], 'local_variables')
        self.globals = named_blocks(s['GLOBAL VARIABLES'], 'global_variables')
        self.threads = named_blocks(s['THREAD VARIABLES'], 'thread_variables')
        self.scopes = scopes(s['SCOPES'])
        self.udts = udts(s['USER DEFINED TYPES'])
        self.files = source_files(s['SOURCE FILES'])
        self.rows = line_rows(s['LINE TABLES'])
        unit = [l for l in s['UNITS'] if 'compiler_name' in l and "''" not in l]
        self.compiler = unit[0].split(':', 1)[1].strip() if unit else '?'
    def spell(self, idx):
        return spell(self.types, idx)

def show(title, items, limit=8):
    print('  %s: %d' % (title, len(items)))
    for item in list(items)[:len(items) if ALL else limit]:
        print('      ' + str(item))

tape = Dump(sys.argv[1]); clang = Dump(sys.argv[2])
print('compilers: %s | %s' % (tape.compiler, clang.compiler))
for label, a, b in (('procedures', tape.procedures, clang.procedures), ('local variables and parameters', tape.locals, clang.locals), ('global variables', tape.globals, clang.globals),
                    ('thread variables', tape.threads, clang.threads), ('type nodes', tape.types, clang.types), ('records and enums', [u for v in tape.udts.values() for u in v], [u for v in clang.udts.values() for u in v]), ('line rows', tape.rows, clang.rows),
                    ('source files', tape.files, clang.files)):
    print('%-32s tape %7d   clang %7d' % (label, len(a) - (1 if label in ('procedures', 'local variables and parameters', 'global variables', 'thread variables') else 0),
                                           len(b) - (1 if label in ('procedures', 'local variables and parameters', 'global variables', 'thread variables') else 0)))

# Procedures: the names, and each common one's type.
tp = {p['name']: p for p in tape.procedures if p['name']}; cp = {p['name']: p for p in clang.procedures if p['name']}
common = sorted(set(tp) & set(cp))
print('\nprocedures in both: %d; in clang\'s alone: %d; in the tape path\'s alone: %d (it compiles the static functions nothing calls)' % (len(common), len(set(cp) - set(tp)), len(set(tp) - set(cp))))
show("in clang's alone", sorted(set(cp) - set(tp)))
different = [(n, tape.spell(int(tp[n]['fields'].get('type_idx', 0))), clang.spell(int(cp[n]['fields'].get('type_idx', 0)))) for n in common]
different = [d for d in different if d[1] != d[2]]
show('common procedures whose type is spelled differently', different)
kinds = collections.Counter((p['fields'].get('kind', ''), p['fields'].get('reg', '')) for p in tape.procedures if p['name'])
print('  the tape path\'s procedures\' frame bases: %s; clang\'s: %s' % (dict(kinds), dict(collections.Counter((p['fields'].get('kind', ''), p['fields'].get('reg', '')) for p in clang.procedures if p['name']))))

# Locals and parameters of the common procedures: the names with their types, as a multiset a procedure.
def by_procedure(dump):
    out = collections.defaultdict(list)
    for v in dump.locals:
        if '::' in v['name']:
            proc, name = v['name'].split('::', 1)
            out[proc].append((name, dump.spell(int(v['fields'].get('type_idx', 0))), v['fields'].get('kind', ''), v['fields'].get('reg', '')))
    return out
tl = by_procedure(tape); cl = by_procedure(clang)
same = 0; differing = []; names_same = 0
for n in common:
    a = sorted((v[0], v[1]) for v in tl.get(n, [])); b = sorted((v[0], v[1]) for v in cl.get(n, []))
    names_same += sorted(v[0] for v in a) == sorted(v[0] for v in b)
    if a == b: same += 1
    else: differing.append((n, [x for x in a if x not in b][:4], [x for x in b if x not in a][:4]))
print('\ncommon procedures whose parameters and locals have the same names: %d of %d; the same names and types: %d' % (names_same, len(common), same))
show('differing (procedure, the tape path\'s alone, clang\'s alone)', differing, 12)
tape_common = [v for n in common for v in tl.get(n, [])]; clang_common = [v for n in common for v in cl.get(n, [])]
print('  where they live, the tape path\'s: %s' % dict(collections.Counter((v[2], v[3]) for v in tape_common)))
print('  where they live, clang\'s:         %s' % dict(collections.Counter((v[2], v[3]) for v in clang_common)))

# The unit's objects.
tg = {g['name']: tape.spell(int(g['fields'].get('type_idx', 0))) for g in tape.globals if g['name']}; cg = {g['name']: clang.spell(int(g['fields'].get('type_idx', 0))) for g in clang.globals if g['name']}
print('\nglobal variables in both: %d; in clang\'s alone: %d; in the tape path\'s alone: %d' % (len(set(tg) & set(cg)), len(set(cg) - set(tg)), len(set(tg) - set(cg))))
show("in clang's alone", sorted(set(cg) - set(tg)))
show('common ones whose type is spelled differently', [(n, tg[n], cg[n]) for n in sorted(set(tg) & set(cg)) if tg[n] != cg[n]])
tt = {g['name'] for g in tape.threads if g['name']}; ct = {g['name'] for g in clang.threads if g['name']}
print('thread variables in both: %d; in clang\'s alone: %s; in the tape path\'s alone: %s' % (len(tt & ct), sorted(ct - tt), sorted(tt - ct)))

# Records and enums: the members of the ones both have. A name's records are compared as a set (the tape path has
# those of the functions clang leaves out too): every one of clang's must be one of the tape path's.
both = sorted((set(tape.udts) & set(clang.udts)) - {''})
def members(dump, name):
    return {tuple((m[0], m[1], dump.spell(m[2]) if m[1] != 'EnumVal' else m[2], m[3]) for m in one) for one in dump.udts[name]}
unlike = []
for n in both:
    missing = members(clang, n) - members(tape, n)
    if missing:
        theirs = sorted(missing)[0]; ours = sorted(members(tape, n))
        nearest = max(ours, key=lambda one: len(set(one) & set(theirs)))
        unlike.append((n, [m for m in nearest if m not in theirs][:3], [m for m in theirs if m not in nearest][:3]))
print('\nrecords and enums in both: %d; in clang\'s alone: %d; in the tape path\'s alone: %d' % (len(both), len(set(clang.udts) - set(tape.udts)), len(set(tape.udts) - set(clang.udts))))
show("in clang's alone", sorted(set(clang.udts) - set(tape.udts)))
show('common ones with a record of clang\'s whose members are no record\'s of the tape path (the nearest one\'s members alone, clang\'s alone)', unlike)
anonymous = (members(clang, '') - members(tape, '')) if '' in clang.udts and '' in tape.udts else set()
print('  records and enums without a name: the tape path %d, clang %d; of clang\'s, with members no nameless one of the tape path has: %d' % (len(tape.udts.get('', [])), len(clang.udts.get('', [])), len(anonymous)))
for one in sorted(anonymous)[:len(anonymous) if ALL else 4]:
    print('      ' + str(one[:6]))

# Lines: each common procedure's rows inside its outermost scope's range, as (file, line).
def procedure_lines(dump):
    ranges = {}
    for s in dump.scopes.values():
        if 'proc' in s and 'range' in s and s.get('parent', 0) == 0:
            lo, hi = ranges.get(s['proc'], s['range'])
            ranges[s['proc']] = (min(lo, s['range'][0]), max(hi, s['range'][1]))
    rows = sorted(dump.rows)
    starts = [r[0] for r in rows]
    import bisect
    out = {}
    for p in dump.procedures:
        if p['name'] and p['index'] in ranges:
            lo, hi = ranges[p['index']]
            i = bisect.bisect_left(starts, lo)
            lines = []
            while i < len(rows) and rows[i][0] < hi:
                if rows[i][3] != 0:
                    lines.append((dump.files[rows[i][2]] if rows[i][2] < len(dump.files) else '?', rows[i][3]))
                i += 1
            out[p['name']] = lines
    return out
tlines = procedure_lines(tape); clines = procedure_lines(clang)
with_lines = [n for n in common if tlines.get(n) and clines.get(n)]
same_file = sum(1 for n in with_lines if {f for f, _ in tlines[n]} & {f for f, _ in clines[n]})
shared = sum(len(set(tlines[n]) & set(clines[n])) for n in with_lines)
print('\ncommon procedures with rows in both: %d of %d; whose rows share a file: %d' % (len(with_lines), len(common), same_file))
print('  distinct (file, line) of those procedures: the tape path %d, clang %d, in both %d' % (sum(len(set(tlines[n])) for n in with_lines), sum(len(set(clines[n])) for n in with_lines), shared))
tape_only = collections.Counter(); clang_only = collections.Counter()
for n in with_lines:
    tape_only[n] = len(set(tlines[n]) - set(clines[n])); clang_only[n] = len(set(clines[n]) - set(tlines[n]))
print('  procedures whose every line of clang\'s is a line of the tape path\'s: %d; whose every line of the tape path\'s is a line of clang\'s: %d' % (sum(1 for n in with_lines if clang_only[n] == 0), sum(1 for n in with_lines if tape_only[n] == 0)))
show('procedures with the most lines only clang has', [(n, c, sorted(set(clines[n]) - set(tlines[n]))[:5]) for n, c in clang_only.most_common(5) if c], 5)
show('procedures with the most lines only the tape path has', [(n, c, sorted(set(tlines[n]) - set(clines[n]))[:5]) for n, c in tape_only.most_common(5) if c], 5)
