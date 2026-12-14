# census3.py DIR: novelty below the statement. A statement body is cut into operand phrases (a name, a constant or a
# string that is not a callee, with the prefix operators right before it and the members and constant subscripts
# after it) and its skeleton (everything else, each phrase one mark that carries the phrase's form and its
# result's class). A token is new where its phrase's key, or its skeleton's, is seen for the first time.
import collections, sys
import steps
S = steps.load(sys.argv[1])
I = steps.intervals(S)
N = S.names; K = S.K
bodies = [x for x in I if x[0] == 'body']
BT = sum(x[2] - x[1] for x in bodies)
PRIM = {K['<identifier>'], K['<int>'], K['<number>'], K['<string>']}
PREFIX = {K['*'], K['&'], K['!'], K['-'], K['~']}
LP, RP, LB, RB, DOT, ARROW = K['('], K[')'], K['['], K[']'], K['.'], K['->']
OPERANDISH = {K[')'], K[']'], K['<identifier>'], K['<int>'], K['<number>'], K['<string>']}

def phrases(p0, p1):
    # yields (a, b) token ranges of operand phrases in [p0, p1)
    out = []; i = p0; kinds = S.kinds
    while i < p1:
        k = kinds[i]
        if k in PRIM:
            a = i
            # prefix operators right before it, where they are unary (what is before them is not an operand's end)
            while a > p0 and kinds[a - 1] in PREFIX and (a - 1 == p0 or kinds[a - 2] not in OPERANDISH) and (not out or out[-1][1] <= a - 1): a -= 1
            b = i + 1
            if k == K['<identifier>'] and b < p1 and kinds[b] == LP:
                i += 1; continue   # a callee (or a declared function): the skeleton's
            if k == K['<identifier>'] and steps.binding(S, i)[1] in (steps.V_TYPEDEF, 0) and kinds[i - 1] not in (DOT, ARROW):
                i += 1; continue   # a type's name, a declared name, a label: the skeleton's
            while b < p1:
                if kinds[b] in (DOT, ARROW) and b + 1 < p1 and kinds[b + 1] == K['<identifier>']: b += 2
                elif kinds[b] == LB and b + 2 < p1 and kinds[b + 1] == K['<int>'] and kinds[b + 2] == RB: b += 3
                else: break
            if b < p1 and kinds[b] == LP: i = b; out.append((a, b)); continue
            out.append((a, b)); i = b
        else:
            i += 1
    return out

def result_class(a, b):
    # a rough class of the phrase's value: the last member's type's, or the name's binding's, adjusted for * and &
    last = None
    for i in range(b - 1, a - 1, -1):
        if S.kinds[i] == K['<identifier>']: last = i; break
    if last is None: return 'const'
    if S.kinds[last - 1] in (DOT, ARROW) and last - 1 >= a:
        ty = S.members[2 * last]
    else:
        ty = steps.binding(S, last)[0]
    pre = [N[S.kinds[i]] for i in range(a, b) if S.kinds[i] in PREFIX and i < last]
    for p in reversed(pre):
        if p == '*': ty = ty - 1 if ty & 7 else ty
        elif p == '&': return 9
    return steps.type_class(S, ty)

for level in (0, 1, 2):
    seen_p = set(); seen_s = set(); new_tokens = 0; new_p_tokens = 0; new_s_tokens = 0; np = 0; ptoks = 0
    for kind, p0, p1, c0, c1, snap, mi in bodies:
        ph = phrases(p0, p1)
        covered = set()
        skel = []
        j = p0; fresh_p = 0
        for a, b in ph:
            for i in range(j, a): skel.append(steps.word(S, i, level))
            form = tuple(S.kinds[i] for i in range(a, b))
            skel.append(('ph', form if level == 0 else (form, result_class(a, b))))
            key = (form,) if level == 0 else steps.key(S, a, b, level)
            np += 1; ptoks += b - a
            if key not in seen_p: seen_p.add(key); fresh_p += b - a
            j = b
        for i in range(j, p1): skel.append(steps.word(S, i, level))
        skel = tuple(skel)
        stoks = (p1 - p0) - sum(b - a for a, b in ph)
        if skel not in seen_s: seen_s.add(skel); new_s_tokens += stoks
        new_p_tokens += fresh_p
    print('level %d: %d phrases hold %d of the bodies\' %d tokens (%.1f%%), %d distinct; %d distinct skeletons; tokens in a first-seen phrase %.1f%%, in a first-seen skeleton %.1f%%; new in all %.1f%%'
          % (level, np, ptoks, BT, 100.0 * ptoks / BT, len(seen_p), len(seen_s), 100.0 * new_p_tokens / BT, 100.0 * new_s_tokens / BT, 100.0 * (new_p_tokens + new_s_tokens) / BT))
