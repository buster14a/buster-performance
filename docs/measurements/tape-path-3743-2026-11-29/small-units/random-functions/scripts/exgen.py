#!/usr/bin/env python3
# exgen.py SEED COUNT OUT.c: random functions of expressions and statements inside what the tape path compiles, to
# run against clang. Every function has the same locals (integers of each width and sign, a double, a float, a record
# and a pointer to it, a pointer into an array) and a few statements over them; it returns a checksum of all of them.
# Nothing in an expression depends on the order its operands are evaluated in: one assignment a statement (the
# statement's own), and calls that add to one counter and return what their arguments give. Signed arithmetic wraps
# (build clang's side with -fwrapv); shifts' counts are masked, left shifts are of unsigned values, divisors are 1 to
# 8, and a floating value goes to an integer through clampd.
import random, sys

class Gen:
    def __init__(self, seed):
        self.r = random.Random(seed)
        self.n = 0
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
        for _ in range(g.r.randrange(4, 9)):
            out.write(g.statement(2, 1))
        out.write("    unsigned long H = (unsigned long)a;\n")
        for v in ["b", "i", "u", "w", "h", "c8", "sc", "us", "s.a", "s.b", "s.c", "(long)(clampd(d) * 16.0)", "(long)(clampd(f) * 16.0)", "(long)(clampd(s.d) * 16.0)", "(long)(ps == &s)", "(long)(p - cells)"]:
            out.write("    H = H * 31 + (unsigned long)%s;\n" % v)
        out.write("    return (long)(H >> 1);\n}\n\n")
    out.write("long (*const ex_functions[])(long, long, long*, double) = {\n")
    for f in range(1, count + 1): out.write("    f%d,\n" % f)
    out.write("};\nconst long ex_count = %d;\n" % count)
    out.close()

main()
