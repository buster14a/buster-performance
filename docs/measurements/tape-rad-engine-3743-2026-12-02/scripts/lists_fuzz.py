#!/usr/bin/env python3
# Random X-macro lists compiled by two builds of the compiler (#3743's plans where the engine reads a list, and object-
# like macros kept from their second use): the verdict (the tape path's reason for leaving, or none), the exit
# status, what is printed and the object must be the same, with -w and without. The lists are function-like (taking
# X) or object-like (using X itself), in the unit's file or in a system header (where macros are read lazily); each
# X's body pastes, stringifies (directly, through STR and XSTR), calls helpers, names the list itself (painted there)
# or ends with a function-like macro's name; the entries' arguments are names, numbers, strings, empty, several
# tokens, parenthesized commas, or macros' names. The lists are used in enums, string tables, sums, switches, inside
# other macros' arguments and in #if lines.
# Usage: lists_fuzz.py BASE HEAD SEED COUNT
import hashlib, os, random, subprocess, sys

base, head, seed, count = sys.argv[1], sys.argv[2], int(sys.argv[3]), int(sys.argv[4])
work = os.path.join(os.path.dirname(os.path.abspath(__file__)), 'lwork-%d' % seed)
os.makedirs(os.path.join(work, 'sys'), exist_ok=True)

HELPERS = '''#define STR(x) #x
#define XSTR(x) STR(x)
#define CAT(a, b) a ## b
#define XCAT(a, b) CAT(a, b)
#define ID(x) x
#define FIRST(a, ...) a
#define ONE 1
#define EMPTY
#define pre_e1 101
#define SQ(x) ((x) * (x))
'''

def make_unit(r):
    entries = []
    rest_given = r.random() < 0.4       # entries with variable arguments: every X then has a `...`
    n_entries = r.randint(1, 12)
    for i in range(n_entries):
        pick = r.random()
        if pick < 0.75:
            name = 'e%d' % i
        elif pick < 0.8:
            name = ''                       # empty
        elif pick < 0.84:
            name = 'e%d e%d' % (i, i)       # two tokens
        elif pick < 0.86:
            name = '"s%d"' % i              # a string
        elif pick < 0.9:
            name = 'ONE'                    # an object-like macro's name
        elif pick < 0.92:
            name = 'SQ(%d)' % i             # an invocation
        elif pick < 0.94:
            name = '(e%d, e%d)' % (i, i)    # a parenthesized comma
        elif pick < 0.95:
            name = 'EMPTY'
        else:
            name = 'e1'                     # pastes to pre_e1, a macro's name
        value = str(i + 1) if r.random() < 0.9 else r.choice(['ONE', '(%d + 1)' % i, 'SQ(%d)' % i, '%du' % (i + 1)])
        extra = r.choice(['', '', '', ', x', ', x, y', ', "z"', ', (1, 2)', ', ONE']) if rest_given else ''
        if not rest_given and r.random() < 0.01:
            extra = ', 9'                   # one argument too many
        entries.append('X(%s, %s%s)' % (name, value, extra))
    glue = r.choice([' ', ' ', ' ', ' \\\n  '])
    object_like = r.random() < 0.35
    list_name = 'OLIST' if object_like else 'LIST'
    if object_like:
        list_def = '#define OLIST' + ' \\\n  ' + glue.join(entries)
    else:
        list_def = '#define LIST(X)' + ' \\\n  ' + glue.join(entries)
    if r.random() < 0.05:
        list_def += ' + 0'
    in_system = r.random() < 0.5

    def x_body(kind):
        variadic = rest_given or r.random() < 0.3
        params = 'a, b, ...' if variadic else 'a, b'
        rest = '__VA_ARGS__'
        if kind == 'enum':
            body = r.choice(['P_ ## a = (b),', 'CAT(P_, a) = (b),', 'XCAT(P_, a) = (b),', 'a ## _P = (b),', 'P_ ## a ## _Q = (b),'])
        elif kind == 'strings':
            body = r.choice(['#a,', 'STR(a),', 'XSTR(a),', '"<" #a ">",', 'STR(b),', '#a #b,', 'XSTR(ID(a)),', '#a, #a,', 'STR(a + b),'])
        elif kind == 'sum':
            body = r.choice(['+ (b)', '+ sizeof(#a)', '+ sizeof(STR(a))', '+ (b) * 2', '+ SQ(b)', '+ ID(b)', '+ (long)sizeof(XSTR(b))'])
        else:
            body = r.choice(['case (b): return #a;', 'case (b): return STR(a);', 'case (b): return XSTR(a);', 'case (b): { static const char s[] = #a; return s; }'])
        tweak = r.random()
        if tweak < 0.12 and kind == 'sum':
            # The list itself, painted inside it (a plan made with it enabled would expand it).
            body += ' + ' + list_name + ('' if object_like else '(FIRST)')
        elif tweak < 0.15 and variadic and kind == 'sum':
            body += ' + (FIRST(' + rest + ', 0))'   # an invocation that reads the variable arguments' commas
        elif tweak < 0.16 and variadic:
            body = body.replace('(b)', '(FIRST(b, ' + rest + '))') if '(b)' in body else body
        elif tweak < 0.18 and variadic and kind == 'strings':
            body = '#' + rest + ','
        elif tweak < 0.2 and kind == 'sum':
            body += ' + ID'                   # a function-like macro's name at its end
        elif tweak < 0.22 and kind == 'strings':
            body = 'L ## #a,'                 # a ## of a #
        elif tweak < 0.24 and kind == 'sum':
            body += ' X'                      # X's own name: painted
        elif tweak < 0.3 and kind == 'sum':
            body = '+ pre_ ## a'              # makes pre_e1, a macro's name, for one entry
        return '#define X(%s) %s' % (params, body)

    uses = []
    kinds = []
    for k in range(r.randint(1, 4)):
        kind = r.choice(['enum', 'strings', 'sum', 'switch'])
        kinds.append(kind)
        ref = 'OLIST' if object_like else 'LIST(X)'
        if kind == 'enum':
            use = 'enum E%d { %s E%d_count };' % (k, ref, k)
            use = use.replace('P_', 'P%d_' % k)
        elif kind == 'strings':
            use = 'static const char* const S%d[] = { %s 0 };' % (k, ref)
        elif kind == 'sum':
            inner = ref
            where = r.random()
            if where < 0.15:
                inner = 'ID(%s)' % ref        # inside another macro's argument
            use = 'static long T%d(long x, long y) { (void)x; (void)y; return 0 %s; }' % (k, inner)
        else:
            use = 'static const char* C%d(int v) { switch (v) { %s default: break; } return ""; }' % (k, ref)
        xdef = x_body(kind).replace('P_', 'P%d_' % k)
        if kind == 'sum' and r.random() < 0.5:
            # X in the text too, after the list made its plan.
            use += '\nstatic long D%d(long x, long y) { (void)x; (void)y; return 0 X(e0, 1%s); }' % (k, ', x, y' if 'FIRST' in xdef else '')
        uses.append((xdef, use, kind, k))
    text = ''
    header = HELPERS
    decl = 'static long LIST = 3, OLIST = 4, e1 = 1, P0_ = 0;\n' if r.random() < 0.3 else ''
    # The names `pre_ ## a` makes, but pre_e1, which is a macro's.
    decl += 'static long %s;\n' % ', '.join('pre_e%d = %d' % (i, i) for i in range(12) if i != 1)
    if in_system:
        header += list_def + '\n'
        text += decl + '#include <defs.h>\n'
    else:
        text += decl + '#include <defs.h>\n' + list_def + '\n'
    if r.random() < 0.15 and not object_like:
        text += '#define X(a, b, ...) + (b)\n#if 0 LIST(X) > 0\n#define IF_RESULT 1\n#else\n#define IF_RESULT 2\n#endif\n#undef X\n'
    else:
        text += '#define IF_RESULT 3\n'
    for xdef, use, kind, k in uses:
        text += xdef + '\n' + use + '\n'
        if r.random() < 0.9:
            text += '#undef X\n'
            if r.random() < 0.1:
                text += '#define X(a, b, ...) b\n'   # another definition between uses
                text += '#undef X\n'
        elif r.random() < 0.5:
            text += '#undef X\n#define X(a, b, ...) b\n#undef X\n'
        else:
            text += '#undef X\n'
    parts = ['IF_RESULT']
    for xdef, use, kind, k in uses:
        if kind == 'enum':
            parts.append('(long)E%d_count' % k)
        elif kind == 'strings':
            parts.append('(long)sizeof(S%d)' % k)
        elif kind == 'sum':
            parts.append('T%d(v, 1)' % k)
        else:
            parts.append('(long)C%d((int)v)[0]' % k)
    text += 'long run(long v)\n{\n    return v + %s;\n}\n' % ' + '.join(parts)
    return header, text

def compile_with(compiler, source, quiet, tag, mode='--tape'):
    obj = os.path.join(work, tag + '.o')
    bails = os.path.join(work, tag + '.bails')
    for path in (obj, bails):
        if os.path.exists(path):
            os.remove(path)
    env = dict(os.environ, BUSTER_TEST_TAPE_BAILS=bails)
    p = subprocess.run([compiler, '-c', mode] + (['-w'] if quiet else []) + ['-isystem', os.path.join(work, 'sys'), '-o', obj, source], env=env, capture_output=True, timeout=60)
    reason = open(bails, errors='replace').read().split('\t')[0] if os.path.exists(bails) else ''
    digest = hashlib.sha256(open(obj, 'rb').read()).hexdigest() if os.path.exists(obj) else 'none'
    return (p.returncode, reason, digest, p.stderr.decode(errors='replace').replace(tag, 'X'))

r = random.Random(seed)
written = left = differ = 0
reasons = {}
for n in range(count):
    header, text = make_unit(r)
    open(os.path.join(work, 'sys', 'defs.h'), 'w').write(header)
    source = os.path.join(work, 'unit.c')
    open(source, 'w').write(text)
    for quiet in (False, True):
        a = compile_with(base, source, quiet, 'base')
        b = compile_with(head, source, quiet, 'head')
        if a != b:
            differ += 1
            keep = os.path.join(work, 'differ-%d-%d%s.c' % (seed, n, '-w' if quiet else ''))
            open(keep, 'w').write('/* defs.h:\n' + header.replace('*/', '* /') + '*/\n' + text)
            print('DIFFER %s: base %r head %r' % (os.path.basename(keep), a[:3], b[:3]))
            print('   base stderr: %s' % a[3][:300].replace('\n', ' | '))
            print('   head stderr: %s' % b[3][:300].replace('\n', ' | '))
        if not quiet:
            if a[1] == '' and a[0] == 0:
                written += 1
            else:
                left += 1
                key = a[1] if a[1] else 'status %d' % a[0]
                reasons[key] = reasons.get(key, 0) + 1
print('seed %d: %d units, %d written by the path, %d left or failed, %d differ' % (seed, count, written, left, differ))
for reason, c in sorted(reasons.items(), key=lambda x: -x[1])[:12]:
    print('  %5d  %s' % (c, reason))
