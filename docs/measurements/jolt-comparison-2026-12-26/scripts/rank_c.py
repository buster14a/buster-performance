"""Jolt's choice of registers for buster's -O0, tried on real C without a change to buster.

  rank_c.py IN.c OUT.c [clang flags...]

buster-wf-cc gives its five registers to a function's scalar locals in the order of their declarations. This ranks them by
their uses, each weighed by 8 for every loop around it, as jolt does (selfhost/jolt.jt, registers()), and hides the losers
with a dead `if(0){(void)&x;}`, which emits no code but makes -O0 leave them in memory. -O0 marks by name, so equal names
in one function count as one local.
"""
import sys
import clang.cindex as ci
from clang.cindex import CursorKind as K, TypeKind as T, StorageClass as S

LOOPS = {K.FOR_STMT, K.WHILE_STMT, K.DO_STMT}
SCALARS = {T.BOOL, T.CHAR_U, T.UCHAR, T.USHORT, T.UINT, T.ULONG, T.ULONGLONG, T.CHAR_S, T.SCHAR, T.SHORT, T.INT, T.LONG,
           T.LONGLONG, T.FLOAT, T.DOUBLE, T.POINTER, T.ENUM}


class Local:
    def __init__(self, name, pointer):
        self.name, self.pointer = name, pointer
        self.weight, self.start, self.end, self.places, self.ok, self.chosen = 0, None, 0, [], True, False


def rank(fn, text, edits, stats):
    body = next((c for c in fn.get_children() if c.kind == K.COMPOUND_STMT), None)
    if body is None:
        return
    names, clock, jumps = {}, [0], [False]

    def declare(c, place):
        t = c.type.get_canonical()
        clock[0] += 1
        ok = t.kind in SCALARS and not t.is_volatile_qualified() and c.storage_class in (S.NONE, S.AUTO)
        old = names.get(c.spelling)
        l = names.setdefault(c.spelling, Local(c.spelling, t.kind == T.POINTER))
        l.pointer |= t.kind == T.POINTER
        l.ok &= ok and place is not None and (text[c.location.offset:c.location.offset + len(c.spelling)] == c.spelling.encode())
        l.start = clock[0] if old is None else l.start
        if place is not None:
            l.places.append(place)
        return l

    start = body.extent.start.offset + 1
    for p in fn.get_arguments():
        if p.spelling:
            declare(p, start)

    def walk(c, weight, scope, place):
        k = c.kind
        if k == K.DECL_REF_EXPR:
            l = names.get(c.spelling)
            if l is not None:
                l.weight += weight
        elif k == K.UNARY_OPERATOR:
            kid = next(c.get_children(), None)
            inner = kid
            while inner is not None and inner.kind == K.PAREN_EXPR:
                inner = next(inner.get_children(), None)
            tokens = text[c.extent.start.offset:c.extent.start.offset + 1]
            if tokens == b"&" and inner is not None and inner.kind == K.DECL_REF_EXPR and inner.spelling in names:
                names[inner.spelling].ok = False
        elif k in (K.LABEL_STMT, K.GOTO_STMT, K.INDIRECT_GOTO_STMT):
            jumps[0] = True
        if k == K.COMPOUND_STMT:
            scope = []
        if k == K.DECL_STMT:
            end = c.extent.end.offset
            here = place if place is not None else (end if text[end - 1:end] == b";" else None)
            for d in c.get_children():
                if d.kind == K.VAR_DECL:
                    for e in d.get_children():
                        walk(e, weight, scope, None)
                    scope.append(declare(d, here))
            return
        kids = list(c.get_children())
        if k in LOOPS:
            inner = weight * 8 if weight < 65536 else weight
            block = next((x for x in reversed(kids) if x.kind == K.COMPOUND_STMT), None)
            own = []
            for n, x in enumerate(kids):
                head = k == K.FOR_STMT and n == 0 and len(kids) > 1 and x.kind == K.DECL_STMT
                walk(x, weight if head else inner, own if head else scope, (block.extent.start.offset + 1 if block else None) if head else None)
            for l in own:
                l.end = clock[0] + 1
            return
        for x in kids:
            walk(x, weight, scope, None)
        if k == K.COMPOUND_STMT:
            for l in scope:
                l.end = clock[0] + 1

    walk(body, 1, [], None)
    locals_ = sorted((l for l in names.values() if l.ok), key=lambda l: l.start)
    for l in locals_:
        if jumps[0] or not l.end:
            l.end = clock[0] + 1

    def fits():
        chosen = [l for l in locals_ if l.chosen]
        for i, l in enumerate(chosen):
            held = sum(o.end > l.start for o in chosen[:i])
            if held > 4 or (held == 4 and l.pointer):
                return False
        return True

    for l in sorted(locals_, key=lambda l: -l.weight):
        l.chosen = True
        l.chosen = fits()
    losers = [l for l in locals_ if not l.chosen]
    stats[0] += 1
    stats[1] += bool(losers)
    stats[2] += len(locals_)
    stats[3] += len(losers)
    for l in losers:
        for p in set(l.places):
            edits.setdefault(p, []).append(l.name)


def main():
    source, target, flags = sys.argv[1], sys.argv[2], sys.argv[3:]
    sys.setrecursionlimit(100000)
    text = open(source, "rb").read()
    unit = ci.Index.create().parse(source, flags)
    bad = [d for d in unit.diagnostics if d.severity >= 3]
    for d in bad[:5]:
        print(d, file=sys.stderr)
    edits, stats = {}, [0, 0, 0, 0]
    for c in unit.cursor.get_children():
        if c.kind == K.FUNCTION_DECL and c.is_definition() and c.location.file and c.location.file.name == source:
            rank(c, text, edits, stats)
    out, at = [], 0
    for p in sorted(edits):
        out.append(text[at:p])
        out.append(b"if(0){" + b"".join(b"(void)&" + n.encode() + b";" for n in sorted(set(edits[p]))) + b"}")
        at = p
    out.append(text[at:])
    open(target, "wb").write(b"".join(out))
    print(f"{source}: {stats[0]} functions, {stats[1]} with more scalars than registers, {stats[3]} of {stats[2]} scalars hidden")


main()
