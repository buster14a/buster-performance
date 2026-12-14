import collections
names = {}
for l in open('names.txt'):
    p = l.rstrip('\n').split(' ', 1)
    if len(p) == 2 and p[0].isdigit(): names[int(p[0])] = p[1]
kinds = open('kinds.bin', 'rb').read()
inv = {v: k for k, v in names.items()}
LB, RB, SEMI, LP, RP = inv['{'], inv['}'], inv[';'], inv['('], inv[')']
spell = lambda k: names.get(k, '?')
OPER = {'<identifier>', '<int>'}
P1 = {'(', ')', ',', ';', '=', '->', '.', '[', ']', '+', '-', '*', '&', '|', '^', '<<', '>>', '<', '>', '<=', '>=', '==', '!=', '!', '~', '+=', '-=', '|=', '&=', '^=', '<<=', '>>=', '*=', '++', '--'}
P2 = P1 | {'&&', '||'}
P3 = P2 | {'/', '%', '/=', '%=', '?', ':'}
HEADS = {'if', 'while', 'return', 'else', '{', '}'}
depth = 0; in_fn = False; paren = 0; cur = []
tot = 0; pieces = 0
cls = collections.Counter(); clsn = collections.Counter()
other = collections.Counter()
i = 0; n = len(kinds)
while i < n:
    k = kinds[i]
    if depth == 0:
        if k == LB: in_fn = i > 0 and kinds[i - 1] == RP; depth = 1; cur = []
        i += 1; continue
    if not in_fn:
        if k == LB: depth += 1
        elif k == RB: depth -= 1
        i += 1; continue
    tot += 1
    if k == LP: paren += 1
    elif k == RP: paren -= 1
    if k == LB: depth += 1
    elif k == RB: depth -= 1
    cur.append(spell(k))
    if paren == 0 and k in (SEMI, LB, RB):
        pieces += 1; t = len(cur); s = set(cur)
        body = s - OPER
        if t == 1: c = 'a lone } { or ;'
        elif cur[0] in ('<identifier>', '(', '*', '++', '--', '&') and not (len(cur) > 1 and cur[0] == '<identifier>' and cur[1] in ('<identifier>', '*') and False):
            c = 'expression: tier 1' if body <= P1 else 'expression: with && ||' if body <= P2 else 'expression: with / % ?:' if body <= P3 else 'expression: other tokens'
        elif cur[0] in ('if', 'while', 'return') or (cur[0] == '}' and len(cur) > 2 and cur[1] == 'else' and cur[2] == 'if') or cur[0] == 'else':
            b = body - HEADS
            c = 'if/while/return/else: tier 1' if b <= P1 else 'if/while/return/else: with && ||' if b <= P2 else 'if/while/return/else: with / % ?:' if b <= P3 else 'if/while/return/else: other tokens'
        elif cur[0] in ('for', 'switch', 'case', 'default', 'do', 'goto', 'break', 'continue'):
            c = 'for/switch/case/do/goto/break/continue'
        else:
            c = 'declaration or other (%s)' % ('with =' if '=' in s else 'plain')
        cls[c] += t; clsn[c] += 1
        if c.endswith('other tokens'):
            for x in body - P3 - HEADS: other[x] += 1
        cur = []
    i += 1
print('body tokens %d, pieces %d' % (tot, pieces))
for c, t in sorted(cls.items(), key=lambda kv: -kv[1]): print('%6.2f%% of tokens  %6d pieces  %s' % (100.0 * t / tot, clsn[c], c))
print('what the "other tokens" pieces hold:', ', '.join('%s %d' % kv for kv in other.most_common(18)))
