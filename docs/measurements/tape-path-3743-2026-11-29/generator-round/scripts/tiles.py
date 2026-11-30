#!/usr/bin/env python3
# tiles.py SOURCE: a census of "tiles" in preprocessed C: runs of consecutive expression statements inside function
# bodies with no declaration, no control statement and no block edge between them, under two rules for what splits a
# run (strict: a call or a short-circuit operator ends it; loose: only short-circuit operators do). Counts tokens and
# operations (operators, member accesses, subscripts, assignments, calls) by the size of the tile they fall in.
import re, sys, collections
src = open(sys.argv[1]).read()
tok_re = re.compile(r'[A-Za-z_]\w*|\d[\w.]*|"(?:[^"\\\n]|\\.)*"|\'(?:[^\'\\\n]|\\.)*\'|\.\.\.|->|<<=|>>=|[-+*/%&|^=!<>]=|&&|\|\||\+\+|--|<<|>>|\S')
toks = tok_re.findall(src)
ident = re.compile(r'[A-Za-z_]\w*$')
kw_control = {'if', 'else', 'while', 'for', 'do', 'switch', 'case', 'default', 'return', 'goto', 'break', 'continue'}
kw_type = {'int', 'char', 'short', 'long', 'unsigned', 'signed', 'float', 'double', 'void', 'struct', 'union', 'enum', 'const', 'volatile', 'static', 'register', 'extern', 'typedef', '_Bool', 'auto', 'inline', '__extension__', '__inline', '__attribute__', '_Alignas', '_Atomic', '__int128', 'restrict'}
# typedef names: the identifier before ';' of each file-scope typedef, and after '(*'
typedefs = set()
depth = 0; i = 0; n = len(toks)
while i < n:
    t = toks[i]
    if t == '{': depth += 1
    elif t == '}': depth -= 1
    elif t == 'typedef' and depth == 0:
        j = i; d = 0
        while j < n and not (toks[j] == ';' and d == 0):
            if toks[j] == '{': d += 1
            elif toks[j] == '}': d -= 1
            j += 1
        seg = toks[i:j]
        for k in range(len(seg) - 1, 0, -1):
            if ident.match(seg[k]) and (k == len(seg) - 1 or seg[k + 1] in (')', '[', ',')):
                typedefs.add(seg[k]); break
        for k in range(len(seg) - 2):
            if seg[k] == '(' and seg[k + 1] == '*' and ident.match(seg[k + 2]):
                typedefs.add(seg[k + 2])
        i = j
    i += 1
binary = {'+', '-', '*', '/', '%', '&', '|', '^', '<<', '>>', '<', '>', '<=', '>=', '==', '!=', '=', '+=', '-=', '*=', '/=', '%=', '&=', '|=', '^=', '<<=', '>>=', '.', '->', '[', '++', '--', '!', '~'}
# walk function bodies: statements at any depth >= 1 inside a function definition
stats = collections.Counter(); body_ops = [0]
tiles = {'strict': [], 'loose': []}
run = {'strict': None, 'loose': None}
def close(rule):
    if run[rule] is not None:
        tiles[rule].append(run[rule]); run[rule] = None
def close_all():
    close('strict'); close('loose')
i = 0; depth = 0; in_fn = False; fn_depth = 0
while i < n:
    t = toks[i]
    if depth == 0:
        # find a function body: '{' at depth 0 preceded by ')'
        if t == '{':
            in_fn = i > 0 and toks[i - 1] == ')'
            if in_fn: body_ops.append(0)
            depth = 1; i += 1; close_all(); continue
        i += 1; continue
    if t == '{':
        depth += 1; i += 1; close_all(); stats['block edges'] += 1; continue
    if t == '}':
        depth -= 1; i += 1; close_all(); continue
    if not in_fn:
        i += 1; continue
    # a statement: tokens up to ';' at paren depth 0, or a control keyword's head
    j = i; par = 0; brace = 0
    if t in kw_control:
        # the keyword and, for if/while/for/switch, its parenthesised head
        j = i + 1
        if t in ('if', 'while', 'for', 'switch') and j < n and toks[j] == '(':
            par = 0
            while j < n:
                if toks[j] == '(': par += 1
                elif toks[j] == ')':
                    par -= 1
                    if par == 0:
                        j += 1; break
                j += 1
        elif t in ('return', 'goto', 'break', 'continue'):
            par = 0
            while j < n and not (toks[j] == ';' and par == 0):
                if toks[j] in ('(', '[', '{'): par += 1
                elif toks[j] in (')', ']', '}'): par -= 1
                j += 1
            j += 1
        elif t in ('case', 'default'):
            par = 0; q = 0
            while j < n and not (toks[j] == ':' and par == 0 and q == 0):
                if toks[j] in ('(', '['): par += 1
                elif toks[j] in (')', ']'): par -= 1
                elif toks[j] == '?': q += 1
                elif toks[j] == ':': q -= 1
                j += 1
            j += 1
        seg = toks[i:j]
        body_ops[-1] += sum(1 for x in seg if x in binary) + sum(1 for k in range(len(seg) - 1) if seg[k + 1] == '(' and ident.match(seg[k]) and seg[k] not in kw_control and seg[k] != 'sizeof')
        stats['control statements'] += 1; stats['control tokens'] += len(seg)
        stats['%s heads' % t] += 1; stats['%s tokens' % t] += len(seg)
        close_all(); i = j; continue
    while j < n and not (toks[j] == ';' and par == 0 and brace == 0):
        if toks[j] in ('(', '['): par += 1
        elif toks[j] in (')', ']'): par -= 1
        elif toks[j] == '{': brace += 1
        elif toks[j] == '}': brace -= 1
        j += 1
    seg = toks[i:j + 1]
    i = j + 1
    first = seg[0]
    if first in kw_type or first in typedefs and len(seg) > 2 and (ident.match(seg[1]) or seg[1] == '*'):
        stats['declarations'] += 1; stats['declaration tokens'] += len(seg); close_all(); continue
    if len(seg) > 1 and seg[1] == ':' and ident.match(first):
        stats['labels'] += 1; close_all(); continue
    if seg == ['(', '(', 'void', ')', '(', '0', ')', ')', ';'] or seg == [';']:
        # an expanded assert, or an empty statement: no code, and nothing a run would have to stop for
        stats['statements without code'] += 1; stats['tokens without code'] += len(seg); continue
    ops = sum(1 for x in seg if x in binary)
    calls = sum(1 for k in range(len(seg) - 1) if seg[k + 1] == '(' and (ident.match(seg[k]) and seg[k] not in ('sizeof',) or seg[k] == ')'))
    shorts = sum(1 for x in seg if x in ('&&', '||', '?'))
    stats['expression statements'] += 1; stats['expression tokens'] += len(seg); stats['expression operations'] += ops + calls
    body_ops[-1] += ops + calls
    stats['with a call'] += calls != 0; stats['with a short-circuit'] += shorts != 0
    for rule, split in (('strict', calls != 0 or shorts != 0), ('loose', shorts != 0)):
        if split:
            close(rule); stats[rule + ' statements outside'] += 1; stats[rule + ' tokens outside'] += len(seg)
        else:
            if run[rule] is None: run[rule] = [0, 0, 0]
            run[rule][0] += 1; run[rule][1] += len(seg); run[rule][2] += ops + calls
close_all()
print(len(toks), 'tokens;', len(typedefs), 'typedef names')
for k in ('expression statements', 'expression tokens', 'expression operations', 'with a call', 'with a short-circuit', 'declarations', 'declaration tokens', 'control statements', 'control tokens', 'if heads', 'if tokens', 'while heads', 'while tokens', 'for heads', 'for tokens', 'return heads', 'return tokens', 'switch heads', 'case heads', 'statements without code', 'tokens without code', 'block edges', 'labels'):
    print('  %-28s %d' % (k, stats[k]))
for rule in ('strict', 'loose'):
    ts = tiles[rule]
    print('== %s: %d tiles, %d statements, %d tokens, %d operations in them; %d statements (%d tokens) outside' % (rule, len(ts), sum(t[0] for t in ts), sum(t[1] for t in ts), sum(t[2] for t in ts), stats[rule + ' statements outside'], stats[rule + ' tokens outside']))
    total_ops = sum(t[2] for t in ts)
    for lo, hi in ((1, 1), (2, 3), (4, 7), (8, 15), (16, 31), (32, 10**9)):
        sel = [t for t in ts if lo <= t[2] <= hi]
        print('   tiles of %s operations: %6d tiles, %6d statements, %5.1f%% of the tiles\' operations' % (('%d' % lo if lo == hi else '%d to %d' % (lo, hi) if hi < 10**9 else '%d or more' % lo), len(sel), sum(t[0] for t in sel), 100.0 * sum(t[2] for t in sel) / max(1, total_ops)))
    print('   statements a tile: mean %.2f; operations a tile: mean %.2f' % (sum(t[0] for t in ts) / max(1, len(ts)), total_ops / max(1, len(ts))))

body_ops = sorted(x for x in body_ops if x)
tot = sum(body_ops)
print('== function bodies with code: %d; operations in all their expressions (statements and control heads): %d; a body: mean %.1f, median %d' % (len(body_ops), tot, tot / len(body_ops), body_ops[len(body_ops) // 2]))
for lo, hi in ((1, 15), (16, 63), (64, 255), (256, 10**9)):
    sel = [x for x in body_ops if lo <= x <= hi]
    print('   bodies of %s operations: %5d bodies, %5.1f%% of the operations' % (('%d to %d' % (lo, hi) if hi < 10**9 else '%d or more' % lo), len(sel), 100.0 * sum(sel) / tot))
