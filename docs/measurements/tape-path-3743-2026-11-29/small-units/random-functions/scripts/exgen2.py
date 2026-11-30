#!/usr/bin/env python3
# exgen2.py SEED COUNT OUT.c [FEATURES]: exgen.py with more of the language (FEATURES, comma-separated, default all:
# bits, union, array, bool, big, ld, fnptr, enum, builtin, global, literal, goto, ptr). Random functions of expressions and statements inside what the tape path compiles, to
# run against clang. Every function has the same locals (integers of each width and sign, a double, a float, a record
# and a pointer to it, a pointer into an array) and a few statements over them; it returns a checksum of all of them.
# Nothing in an expression depends on the order its operands are evaluated in: one assignment a statement (the
# statement's own), and calls that add to one counter and return what their arguments give. Signed arithmetic wraps
# (build clang's side with -fwrapv); shifts' counts are masked, left shifts are of unsigned values, divisors are 1 to
# 8, and a floating value goes to an integer through clampd.
import random, sys

ALL = "bits,union,array,bool,big,ld,fnptr,enum,builtin,global,literal,goto,ptr"
FEATURES = set((sys.argv[4] if len(sys.argv) > 4 else ALL).split(","))

class Gen:
    def __init__(self, seed):
        self.r = random.Random(seed)
        self.n = 0
        self.labels = []
    def has(self, f):
        return f in FEATURES
    def base_leaf(self):
        k = self.r.randrange(4)
        if k < 2: return self.pick(self.INT_VARS)
        if k == 2: return self.pick(self.CONSTS)
        return "cells[%d]" % self.r.randrange(8)
    def base_fleaf(self):
        return self.pick(["d", "f", "s.d", "1.5", "-0.25"])
    def lazy_pick(self, groups):
        # groups: (feature, [thunks]); one thunk of the enabled ones is called.
        thunks = [t for f, ts in groups if self.has(f) for t in ts]
        return thunks[self.r.randrange(len(thunks))]() if thunks else None
    def extra_int_leaf(self):
        L = self.base_leaf; r = self.r
        v = self.lazy_pick([
            ("bits", [lambda: "bf.lo", lambda: "bf.mid", lambda: "bf.wide", lambda: "bf.hi", lambda: "bf.tail", lambda: "(long)sizeof(bf)"]),
            ("union", [lambda: "un.i", lambda: "un.l", lambda: "un.bytes[%d]" % r.randrange(8), lambda: "un.bytes[%s & 7]" % L()]),
            ("array", [lambda: "arr[%d].a" % r.randrange(3), lambda: "arr[(unsigned)%s %% 3u].b" % L(), lambda: "arr[2].c", lambda: "(&arr[1])->a"]),
            ("bool", [lambda: "flag", lambda: "(flag ? 3 : 4)"]),
            ("big", [lambda: "((long)big)", lambda: "((long)(big >> 64))", lambda: "((long)(ubig >> 70))", lambda: "((long)(big * 3 + %s))" % self.pick(["big", "(__int128)w", "(__int128)(unsigned long)" + L()]), lambda: "((long)((ubig * 5u) >> 60))", lambda: "((long)((big ^ (__int128)ubig) >> 33))"]),
            ("ld", [lambda: "(ld < (long double)%s)" % L(), lambda: "((long)clampd((double)(ld * 0.5L)))"]),
            ("fnptr", [lambda: "fp(%s)" % L(), lambda: "(fp == hl)", lambda: "(x & 2 ? hl : hneg)(%s)" % L()]),
            ("enum", [lambda: "((long)en)", lambda: "(en == E_B)", lambda: "(en + E_C)"]),
            ("builtin", [lambda: "((long)__builtin_popcountl((unsigned long)%s))" % L(), lambda: "((long)__builtin_clzl((unsigned long)%s | 1))" % L(), lambda: "((long)__builtin_ctzl((unsigned long)%s | 256))" % L(),
                         lambda: "((long)__builtin_bswap32((unsigned)%s))" % L(), lambda: "((long)__builtin_bswap64((unsigned long)%s))" % L(), lambda: "__builtin_expect(%s, 1)" % L(), lambda: "((long)__builtin_popcount((unsigned)%s))" % L()]),
            ("global", [lambda: "table[%s & 7]" % L(), lambda: "gcells[%d]" % r.randrange(4), lambda: "g_static"]),
            ("literal", [lambda: "((struct P){ %s, %s }).b" % (L(), L()), lambda: "((long[3]){ %s, 7, %s })[%s & 1]" % (L(), L(), L())]),
            ("ptr", [lambda: "((long)(&cells[%s & 7] - cells))" % L(), lambda: "(p + 1 > cells)", lambda: "(ps != 0)", lambda: "(*(cells + (%s & 7)))" % L(), lambda: "((*ps).b)", lambda: "((long)((char*)&s.d - (char*)&s))", lambda: "((&s)->c)"]),
        ])
        return v if v is not None else self.base_leaf()
    def extra_float_leaf(self):
        L = self.base_leaf; F = self.base_fleaf
        v = self.lazy_pick([
            ("union", [lambda: "((double)un.f)"]),
            ("array", [lambda: "arr[1].d", lambda: "arr[(unsigned)%s %% 3u].d" % L()]),
            ("ld", [lambda: "((double)ld)", lambda: "((double)(ld * 2.0L + (long double)%s))" % L(), lambda: "((double)(-ld - (long double)%s))" % F(), lambda: "((double)((long double)%s / (ld * ld + 1.0L)))" % F()]),
            ("big", [lambda: "((double)(long)(big >> 3))"]),
        ])
        return v if v is not None else "d"
    def extra_target(self):
        L = self.base_leaf; r = self.r
        v = self.lazy_pick([
            ("bits", [lambda: "bf.lo", lambda: "bf.mid", lambda: "bf.wide", lambda: "bf.hi", lambda: "bf.tail"]),
            ("union", [lambda: "un.l", lambda: "un.i", lambda: "un.bytes[%d]" % r.randrange(8)]),
            ("array", [lambda: "arr[%d].a" % r.randrange(3), lambda: "arr[1].c", lambda: "arr[(unsigned)%s %% 3u].b" % L()]),
            ("bool", [lambda: "flag"]),
            ("global", [lambda: "gcells[%d]" % r.randrange(4), lambda: "g_static"]),
        ])
        return v if v is not None else "a"
    def extra_statement(self, depth, indent):
        pad = "    " * indent
        r = self.r
        def skip():
            label = self.fresh("skip")
            return "if (%s) goto %s;\n%s%s%s:;" % (self.ie(2), label, self.statement(depth - 1, indent), pad, label)
        groups = [
            ("array", [lambda: "s = arr[(unsigned)%s %% 3u];" % self.ie(1), lambda: "arr[%d] = s;" % r.randrange(3), lambda: "arr[0] = arr[2];", lambda: "*ps = arr[1];", lambda: "ps = %s ? &s : &arr[1];" % self.ie(1)]),
            ("union", [lambda: "un.d = clampd(%s);" % self.fe(1), lambda: "un.f = (float)clampd(%s);" % self.fe(1)]),   # (no NaN's bits into un.l)
            ("big", [lambda: "big = (__int128)%s * %s;" % (self.pick(["a", "b"]), self.pick(["a", "b"])), lambda: "big += (__int128)(unsigned long)%s;" % self.ie(1), lambda: "big = (__int128)(%s + 1) * %s;" % (self.pick(["a", "b"]), self.pick(["a", "b"])), lambda: "ubig = (ubig << %d) ^ (unsigned __int128)(unsigned long)%s;" % (r.randrange(1, 100), self.ie(1)),
                     lambda: "big = big - (__int128)((unsigned __int128)(unsigned long)%s << 40);" % self.ie(1), lambda: "ubig >>= %d;" % r.randrange(1, 90), lambda: "big >>= %d;" % r.randrange(1, 90)]),
            ("ld", [lambda: "ld = (long double)%s;" % self.fe(1), lambda: "ld = ld * 0.5L + (long double)%s;" % self.ie(1), lambda: "ld -= (long double)%s;" % self.fe(1), lambda: "d = (double)(ld + 1.0L);"]),
            ("fnptr", [lambda: "fp = %s ? hl : hneg;" % self.ie(1)]),
            ("enum", [lambda: "en = (enum E)(%s & 7);" % self.ie(1), lambda: "en = %s ? E_A : E_C;" % self.ie(1)]),
            ("ptr", [lambda: "p = cells + (%s & 3) + 1;" % self.ie(1), lambda: "pi = %s ? &i : &s.b;" % self.ie(1), lambda: "p += (p < cells + 4);"]),
            ("bool", [lambda: "flag = %s;" % self.ie(2), lambda: "flag = !flag;", lambda: "flag = %s;" % self.fe(1)]),
        ]
        if depth > 0: groups.append(("goto", [skip]))
        v = self.lazy_pick(groups)
        return pad + (v if v is not None else ";") + "\n"

    def pick(self, xs):
        return xs[self.r.randrange(len(xs))]
    def fresh(self, stem):
        self.n += 1
        return "%s%d" % (stem, self.n)

    INT_VARS = ["a", "b", "i", "u", "w", "h", "c8", "sc", "us"]
    INT_TYPES = ["char", "signed char", "unsigned char", "short", "unsigned short", "int", "unsigned", "long", "unsigned long"]
    CONSTS = ["0", "1", "2", "3", "5", "7", "-1", "-2", "100", "255", "256", "65535", "0x7fffffff", "0x80000000u", "0xffffffffu",
              "(1L << 40)", "-(1L << 33)", "0x7fffffffffffffffL", "1u", "3ul", "-7L", "12345", "'a'"]
    FCONSTS = ["0.0", "1.0", "1.5", "-0.25", "3.0f", "0.5f", "-2.0", "1e10", "1e-3", "100.0f"]

    def int_leaf(self):
        if self.r.randrange(4) == 0: return self.extra_int_leaf()
        k = self.r.randrange(12)
        if k < 5: return self.pick(self.INT_VARS)
        if k < 7: return self.pick(self.CONSTS)
        if k == 7: return "cells[%d]" % self.r.randrange(8)
        if k == 8: return self.pick(["ps->a", "s.b", "s.c", "ps->b", "s.a"])
        if k == 9: return self.pick(["*p", "p[1]", "p[-1]", "p[2]"])
        if k == 10: return "(long)sizeof(%s)" % self.pick(["s", "long", "*ps", "cells", "f"])
        return "(*pi)"

    def ie(self, depth):
        if depth <= 0: return self.int_leaf()
        k = self.r.randrange(100)
        d = depth - 1
        if k < 26:
            op = self.pick(["+", "-", "*", "&", "|", "^", "+", "-"])
            return "(%s %s %s)" % (self.ie(d), op, self.ie(d))
        if k < 30: return "((long)((unsigned long)%s << (%s & 31)))" % (self.ie(d), self.ie(d))
        if k < 33: return "((int)((unsigned)%s << (%s & 15)))" % (self.ie(d), self.ie(d))
        if k < 37: return "(%s >> (%s & 31))" % (self.ie(d), self.ie(d))
        if k < 41: return "(%s %s ((%s & 7) + 1))" % (self.ie(d), self.pick(["/", "%"]), self.ie(d))
        if k < 49: return "(%s %s %s)" % (self.ie(d), self.pick(["<", "<=", ">", ">=", "==", "!="]), self.ie(d))
        if k < 55: return "(%s %s %s)" % (self.ie(d), self.pick(["&&", "||"]), self.ie(d))
        if k < 62: return "(%s ? %s : %s)" % (self.ie(d), self.ie(d), self.ie(d))
        if k < 67: return "(%s(%s))" % (self.pick(["-", "~", "!", "+"]), self.ie(d))
        if k < 74: return "((%s)%s)" % (self.pick(self.INT_TYPES), self.ie(d))
        if k < 78: return "hl(%s)" % self.ie(d)
        if k < 81: return "h2(%s, %s)" % (self.ie(d), self.ie(d))
        if k < 83: return "h3(%s, %s, %s)" % (self.ie(d), self.fe(d), self.ie(d))
        if k < 85: return "h8(%s, %s, %s, %s, %s, %s, %s, %s)" % tuple(self.ie(0) if j % 2 else self.ie(d) for j in range(8))
        if k < 86: return "hsum(%s)" % self.pick(["s", "*ps"])
        if k < 87: return "mk(%s, %s).%s" % (self.ie(d), self.ie(d), self.pick(["a", "b"]))
        if k < 88: return "hva(%d, %s)" % (2, ", ".join(["(long)" + self.ie(d), "(long)" + self.ie(d)]))
        if k < 91: return "(%s %s %s)" % (self.fe(d), self.pick(["<", "<=", ">", ">=", "==", "!="]), self.fe(d))
        if k < 93: return "((long)clampd(%s))" % self.fe(d)
        if k < 94: return "((int)clampd(%s))" % self.fe(d)
        if k < 95: return "(hv(), %s)" % self.ie(d)
        if k < 97:
            t = self.fresh("t")
            return "({ long %s = %s; if (%s) %s = hl(%s); %s; })" % (t, self.ie(d), self.ie(d), t, t, t)
        if k < 98: return "({ if (%s) hv(); else hv2(); %s; })" % (self.ie(d), self.ie(d))
        if k < 99:
            t = self.fresh("k")
            return "({ long %s = 0; do { %s += 1 + (hl(%s) & 1); } while (%s < (%s & 3)); %s; })" % (t, t, t, t, self.ie(d), t)
        return "((unsigned long)(clampd(%s) + 2e9))" % self.fe(d)

    def fe(self, depth):
        if depth <= 0:
            if self.r.randrange(5) == 0: return self.extra_float_leaf()
            k = self.r.randrange(8)
            if k < 3: return self.pick(["d", "f", "s.d", "ps->d"])
            if k < 5: return self.pick(self.FCONSTS)
            if k < 7: return "((double)%s)" % self.int_leaf()
            return "((float)%s)" % self.int_leaf()
        k = self.r.randrange(100)
        d = depth - 1
        if k < 45: return "(%s %s %s)" % (self.fe(d), self.pick(["+", "-", "*", "/", "+", "*"]), self.fe(d))
        if k < 52: return "(-(%s))" % self.fe(d)
        if k < 62: return "(%s ? %s : %s)" % (self.ie(d), self.fe(d), self.fe(d))
        if k < 70: return "hd(%s, %s)" % (self.fe(d), self.fe(d))
        if k < 75: return "hf((float)%s)" % self.fe(d)
        if k < 83: return "((float)%s)" % self.fe(d)
        if k < 88: return "((double)%s)" % self.ie(d)
        if k < 92: return "((float)%s)" % self.ie(d)
        if k < 96: return "((double)(unsigned long)%s)" % self.ie(d)
        return "({ double %s = %s; if (%s) %s = hd(%s, 1.0); %s; })" % ((lambda t: (t, self.fe(d), self.ie(d), t, t, t))(self.fresh("q")))

    def int_target(self):
        if self.r.randrange(4) == 0: return self.extra_target()
        k = self.r.randrange(14)
        if k < 7: return self.pick(self.INT_VARS)
        if k < 9: return "cells[%d]" % self.r.randrange(8)
        if k == 9: return "cells[%s & 7]" % self.ie(1)
        if k == 10: return self.pick(["ps->a", "s.b", "s.c", "ps->b"])
        if k == 11: return self.pick(["*p", "p[1]", "p[-1]"])
        if k == 12: return "(*pi)"
        return "p[%s & 1]" % self.ie(1)

    def statement(self, depth, indent):
        pad = "    " * indent
        if self.r.randrange(5) == 0: return self.extra_statement(depth, indent)
        k = self.r.randrange(100)
        if depth <= 0 or k < 40:
            op = self.pick(["=", "=", "=", "+=", "-=", "*=", "&=", "|=", "^="])
            return pad + "%s %s %s;\n" % (self.int_target(), op, self.ie(self.r.randrange(1, 4)))
        if k < 46:
            op = self.pick(["<<=", ">>="])
            target = self.pick(["u", "w", "us", "c8"]) if op == "<<=" else self.int_target()
            return pad + "%s %s (%s & 7);\n" % (target, op, self.ie(2))
        if k < 50: return pad + "%s %s ((%s & 7) + 1);\n" % (self.int_target(), self.pick(["/=", "%="]), self.ie(2))
        if k < 60: return pad + "%s %s %s;\n" % (self.pick(["d", "f", "s.d", "ps->d"]), self.pick(["=", "=", "+=", "-=", "*="]), self.fe(self.r.randrange(1, 4)))
        if k < 64: return pad + "%s%s;\n" % (self.pick(self.INT_VARS + ["cells[3]", "ps->a", "(*p)"]), self.pick(["++", "--"]))
        if k < 66: return pad + "%s = %s%s;\n" % (self.pick(["a", "b"]), self.pick(["++", "--"]), self.pick(["i", "u", "h", "c8", "cells[1]", "s.b"]))
        if k < 68: return pad + "%s = %s%s;\n" % (self.pick(["a", "b"]), self.pick(["i", "w", "sc", "us", "cells[5]", "ps->b"]), self.pick(["++", "--"]))
        if k < 78:
            text = pad + "if (%s)\n%s{\n%s%s}\n" % (self.ie(2), pad, self.statement(depth - 1, indent + 1), pad)
            if self.r.randrange(2): text += pad + "else\n%s{\n%s%s}\n" % (pad, self.statement(depth - 1, indent + 1), pad)
            return text
        if k < 84:
            v = self.fresh("n")
            return pad + "for (int %s = 0; %s < %d; %s++)\n%s{\n%s%s}\n" % (v, v, self.r.randrange(1, 4), v, pad, self.statement(depth - 1, indent + 1), pad)
        if k < 88:
            v = self.fresh("m")
            return pad + "{\n%s    long %s = %s & 3;\n%s    while (%s-- > 0)\n%s    {\n%s%s    }\n%s}\n" % (pad, v, self.ie(1), pad, v, pad, self.statement(depth - 1, indent + 2), pad, pad)
        if k < 92:
            v = self.fresh("j")
            return pad + "{\n%s    long %s = 0;\n%s    do\n%s    {\n%s%s        %s++;\n%s    } while (%s < (%s & 3));\n%s}\n" % (pad, v, pad, pad, self.statement(depth - 1, indent + 2), pad, v, pad, v, self.ie(1), pad)
        if k < 97:
            return pad + "switch (%s & 3)\n%s{\n%s    case 0:\n%s%s        break;\n%s    case 1:\n%s%s    case 2:\n%s%s        break;\n%s    default:\n%s%s        break;\n%s}\n" % (
                self.ie(2), pad, pad, self.statement(depth - 1, indent + 2), pad, pad, self.statement(depth - 1, indent + 2), pad, self.statement(depth - 1, indent + 2), pad, pad, self.statement(depth - 1, indent + 2), pad, pad)
        return pad + "%s = %s ? %s : %s;\n" % (self.pick(["d", "f"]), self.ie(2), self.fe(2), self.fe(2))

PRELUDE = r'''// Generated by exgen.py (seed %d): see the script.
long g_calls;
struct S { long a; int b; char c; double d; };
struct P { long a; long b; };
__attribute__((noinline)) static long hl(long v) { g_calls += 1; return v * 3 + 1; }
__attribute__((noinline)) static long h2(long v, long w) { g_calls += 10; return v - w * 5; }
__attribute__((noinline)) static long h3(long v, double e, long w) { g_calls += 100; return v + w * 7 + (long)(e > 1.0) - (long)(e < -1.0); }
__attribute__((noinline)) static long h8(long v1, long v2, long v3, long v4, long v5, long v6, long v7, long v8) { g_calls += 1000; return v1 + v2 * 2 + v3 * 3 + v4 * 5 + v5 * 7 + v6 * 11 + v7 * 13 + v8 * 17; }
__attribute__((noinline)) static long hsum(struct S v) { g_calls += 10000; return v.a + v.b * 3 + v.c * 5 + (long)(v.d > 0.0); }
__attribute__((noinline)) static struct P mk(long v, long w) { struct P result = { v + 1, w * 2 }; g_calls += 100000; return result; }
__attribute__((noinline)) static long hva(int count, ...) { __builtin_va_list ap; __builtin_va_start(ap, count); long total = 0; for (int k = 0; k < count; k++) { total = total * 3 + __builtin_va_arg(ap, long); } __builtin_va_end(ap); g_calls += 1000000; return total; }
__attribute__((noinline)) static void hv(void) { g_calls += 10000000; }
__attribute__((noinline)) static void hv2(void) { g_calls += 100000000; }
__attribute__((noinline)) static double hd(double v, double e) { g_calls += 1000000000; return v * 0.5 + e; }
__attribute__((noinline)) static float hf(float v) { g_calls += 10000000000; return v * 1.25f - 1.0f; }
struct B { unsigned lo : 3; int mid : 7; unsigned wide : 20; unsigned hi : 5; signed char tail : 4; };
union U { long l; int i; unsigned char bytes[8]; double d; float f; };
enum E { E_A = -1, E_B = 5, E_C = 1000 };
static const long table[8] = { 3, -1, 4, 1, -5, 9, 2, -6 };
static long gcells[4] = { 10, 20, 30, 40 };
static long g_static = 7;
__attribute__((noinline)) static long hneg(long v) { g_calls += 3; return -v + 2; }
static double clampd(double v) { return v != v ? 0.0 : v > 1e9 ? 1e9 : v < -1e9 ? -1e9 : v; }
'''

def main():
    seed = int(sys.argv[1]); count = int(sys.argv[2])
    out = open(sys.argv[3], "w")
    out.write(PRELUDE % seed)
    for f in range(1, count + 1):
        g = Gen(seed * 100003 + f)
        out.write("static long f%d(long x, long y, long* cells, double dd)\n{\n" % f)
        out.write("    long a = x, b = y;\n    int i = (int)x;\n    unsigned u = (unsigned)y;\n    unsigned long w = (unsigned long)x * 3u;\n")
        out.write("    short h = (short)(x * 7);\n    unsigned char c8 = (unsigned char)y;\n    signed char sc = (signed char)(x - 3);\n    unsigned short us = (unsigned short)(y * 9);\n")
        out.write("    double d = dd;\n    float f = (float)dd * 0.5f;\n    struct S s = { x, (int)y, (char)x, dd };\n    struct S* ps = &s;\n    long* p = cells + 2;\n    int* pi = &i;\n")
        out.write("    struct B bf = { (unsigned)x, (int)y, (unsigned)x * 5u, (unsigned)y, (signed char)x };\n    union U un; un.l = x * 0x0101010101L + y;\n")
        out.write("    struct S arr[3] = { { x, 1, 'a', 0.5 }, { y, 2, 'b', 1.5 }, { x + y, 3, 'c', 2.5 } };\n    _Bool flag = (_Bool)(x & 1);\n")
        out.write("    __int128 big = (__int128)x * y;\n    unsigned __int128 ubig = ((unsigned __int128)(unsigned long)x << 64) | (unsigned long)y;\n    long double ld = (long double)dd * 3.0L;\n")
        out.write("    long (*fp)(long) = (x & 1) ? hl : hneg;\n    enum E en = (enum E)(y & 7);\n")
        for _ in range(g.r.randrange(4, 9)):
            out.write(g.statement(2, 1))
        out.write("    unsigned long H = (unsigned long)a;\n")
        for v in ["b", "i", "u", "w", "h", "c8", "sc", "us", "s.a", "s.b", "s.c", "(long)(clampd(d) * 16.0)", "(long)(clampd(f) * 16.0)", "(long)(clampd(s.d) * 16.0)", "(long)(ps == &s)", "(long)(p - cells)",
                  "bf.lo", "bf.mid", "bf.wide", "bf.hi", "bf.tail", "un.l", "arr[0].a", "arr[1].b", "arr[2].c", "(long)(clampd(arr[1].d) * 16.0)", "flag", "(long)big", "(long)(big >> 64)", "(long)ubig", "(long)(ubig >> 64)",
                  "(long)clampd((double)ld * 16.0)", "(long)(fp == hl)", "(long)en", "gcells[0]", "gcells[1]", "gcells[2]", "gcells[3]", "g_static", "(long)(pi == &i)"]:
            out.write("    H = H * 31 + (unsigned long)%s;\n" % v)
        out.write("    return (long)(H >> 1);\n}\n\n")
    out.write("long (*const ex_functions[])(long, long, long*, double) = {\n")
    for f in range(1, count + 1): out.write("    f%d,\n" % f)
    out.write("};\nconst long ex_count = %d;\n" % count)
    out.close()

main()
