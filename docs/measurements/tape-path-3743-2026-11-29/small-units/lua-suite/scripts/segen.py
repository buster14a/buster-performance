#!/usr/bin/env python3
# segen.py OUT.c: statement expressions under values the expression around holds, one function a (context, body)
# pair. The contexts leave something waiting when the statement expression starts (a product in a register, a store's
# address, an index, a double, a call's earlier argument, its callee); the bodies run a call on one path only (an
# if's arm, glibc's assert's else, a do's body a second time) or run out of registers inside an arm. Nothing in a
# body changes what its context has read, so the operands' order of evaluation is free.
import sys

def bodies(result, counter):
    # Each is an expression: a statement expression (or the comma glibc's assert makes) of `result`'s type.
    return [
        ("if",          "({ if (x > 4) bump(); %s; })" % result),
        ("else",        "({ if (x <= 4) ; else bump(); %s; })" % result),
        ("if-else",     "({ if (x > 4) bump(); else bump2(); %s; })" % result),
        ("do-once",     "({ do { bump(); } while (0); %s; })" % result),
        ("do-twice",    "({ long i = 0; do { bump(); i += 1; } while (i < 2); %s + i; })" % result),
        ("nested-if",   "({ if (x > 2) { if (x > 6) bump(); } %s; })" % result),
        ("assigned",    "({ long t = x; if (t & 1) t = bump3(t); %s + t; })" % result),
        ("if-in-do",    "({ do { if (x > 4) bump(); } while (0); %s; })" % result),
        ("registers",   "({ long t = 0; if (x > 4) { t = (x + 1) * ((x + 2) * ((x + 3) * ((x + 4) * ((x + 5) * ((x + 6) * ((x + 7) * ((x + 8) * ((x + 9) * (x + 10))))))))); } %s + t; })" % result),
        ("assert",      "(__extension__ ({ if (x <= 4) ; else bump(); }), %s)" % result),
        ("assert-full", "((void) sizeof ((x <= 4) ? 1 : 0), __extension__ ({ if (x <= 4) ; else fail(\"x <= 4\", \"se.c\", %d, \"f\"); }), %s)" % (counter, result)),
        ("do-if-else",  "({ long i = 0; do { if (i == 1) bump(); else bump2(); i += 1; } while (i < 3); %s + i; })" % result),
    ]

LONG = "x + 1"
DOUBLE = "d + 0.25"

# (name, statement with %(se)s and maybe %(se2)s, result kind)
contexts = [
    ("product-plus",        "r = (x * 3) + %(se)s;", LONG),
    ("store-constant",      "cells[1] = %(se)s;", LONG),
    ("store-indexed",       "cells[x & 3] = %(se)s;", LONG),
    ("store-computed-add",  "*(cells + (x & 1)) += %(se)s;", LONG),
    ("store-member",        "p->second = %(se)s; r = p->first;", LONG),
    ("double-plus",         "rd = (d * 1.5) + %(se)s;", DOUBLE),
    ("double-of-long",      "rd = (d * 1.5) + (double)%(se)s;", LONG),
    ("argument-second",     "r = two(x + 1, %(se)s);", LONG),
    ("argument-first",      "r = two(%(se)s, x * 3);", LONG),
    ("arguments-both",      "r = two(%(se)s, %(se2)s);", LONG),
    ("argument-double",     "rd = twod(d * 2.0, %(se)s);", DOUBLE),
    ("conditional-plus",    "r = (x & 1 ? 10 : 20) + %(se)s;", LONG),
    ("index",               "r = cells[%(se)s & 3];", LONG),
    ("index-of-sum",        "r = (cells + 1)[%(se)s & 1];", LONG),
    ("nested",              "r = (x * 3) + ({ long u = (x * 5) + %(se)s; u; });", LONG),
    ("comparison-plus",     "r = (x > 2) + %(se)s;", LONG),
    ("less",                "r = (x * 3) < %(se)s;", LONG),
    ("and",                 "r = ((x * 3) && %(se)s);", LONG),
    ("or",                  "r = (x * 3) + ((x & 1) || %(se)s);", LONG),
    ("negated-times",       "r = -(x * 7) * %(se)s;", LONG),
    ("callee",              "r = table[x & 1](%(se)s);", LONG),
    ("callee-plus",         "r = (x * 3) + table[x & 1](%(se)s);", LONG),
    ("literal-element",     "pair = (struct Pair){ x * 3, %(se)s }; r = pair.first;", LONG),
    ("list-element",        "long v[2] = { x * 3, %(se)s }; r = v[0] * 3 + v[1];", LONG),
    ("first",               "r = %(se)s + (x * 3);", LONG),
    ("chain",               "r = (x * 3) + (%(se)s + (x * 5) + %(se2)s);", LONG),
    ("condition",           "if ((x * 3) + %(se)s > 10) r = 1; else r = 2;", LONG),
    ("compound-local",      "r = x; r += %(se)s;", LONG),
    ("store-indexed-call",  "cells[x & 3] += two(x, %(se)s);", LONG),
    ("long-double",         "long double q = x; q = q * 2.0L + (long double)%(se)s; r = (long)q;", LONG),
    ("conditional-arm",     "r = (x * 3) + (x > 0 ? %(se)s : 5);", LONG),
    ("and-right",           "r = (x * 3) + (x > 0 && %(se)s);", LONG),
    ("loop",                "for (long k = 0; k < 2; k += 1) r += (k * 3 + x) * %(se)s;", LONG),
    ("switch",              "switch (((x * 3) + %(se)s) & 3) { case 0: r = 5; break; case 1: r = 6; break; default: r = 7; break; }", LONG),
    ("float-plus",          "float fl = (float)d; rd = (double)((fl * 2.0f) + (float)%(se)s);", LONG),
    ("unsigned-shift",      "r = (long)(((unsigned long)x << 2) ^ (unsigned long)%(se)s);", LONG),
    ("pointer-plus",        "r = *((cells + (x & 1)) + (%(se)s & 1));", LONG),
    ("return-value",        "return (x * 3) + %(se)s;", LONG),
    ("member-of-call",      "r = pair_of(x * 3, %(se)s).second;", LONG),
    ("three-arguments",     "r = three(x * 3, x * 5, %(se)s);", LONG),
    ("char-store",          "bytes[x & 3] = (char)%(se)s; r = bytes[0] + bytes[1] * 3 + bytes[2] * 5 + bytes[3] * 7;", LONG),
    ("double-store",        "doubles[x & 1] = %(se)s; rd = doubles[0] + doubles[1] * 2.0;", DOUBLE),
    ("double-compare",      "r = (d * 1.5) < %(se)s;", DOUBLE),
]

prelude = r'''// Generated by segen.py: statement expressions under waiting values. See the script.
long g_count;
struct Pair { long first; long second; };
__attribute__((noinline)) static void bump(void) { g_count += 1; }
__attribute__((noinline)) static void bump2(void) { g_count += 100; }
__attribute__((noinline)) static long bump3(long t) { g_count += 10000; return t * 2 + 1; }
__attribute__((noinline)) static void fail(const char* what, const char* file, int line, const char* function) { g_count += 1000000 + line + what[0] + file[0] + function[0]; }
__attribute__((noinline)) static long two(long a, long b) { return a * 31 + b; }
__attribute__((noinline)) static long three(long a, long b, long c) { return a * 961 + b * 31 + c; }
__attribute__((noinline)) static double twod(double a, double b) { return a * 3.0 + b; }
__attribute__((noinline)) static struct Pair pair_of(long a, long b) { struct Pair result = { a, b }; return result; }
static long first(long a) { return a + 7; }
static long second(long a) { return a * 5; }
static long (*const table[2])(long) = { first, second };
'''

def main():
    out = open(sys.argv[1], "w")
    out.write(prelude)
    names = []
    counter = 0
    for cname, statement, kind in contexts:
        count = len(bodies(kind, 0))
        for b in range(count):
            counter += 1
            bname, se = bodies(kind, counter)[b]
            bname2, se2 = bodies(kind, counter)[(b + 5) % count]
            name = "f%d" % counter
            names.append((name, cname, bname))
            out.write("// %s: %s, %s\n" % (name, cname, bname))
            out.write("static long %s(long x, long* cells, double d)\n{\n" % name)
            out.write("    long r = 0;\n    double rd = 0.0;\n    struct Pair pair = { x, 0 };\n    struct Pair* p = &pair;\n")
            out.write("    char bytes[4] = { 1, 2, 3, 4 };\n    double doubles[2] = { 0.5, 0.75 };\n")
            out.write("    " + statement % {"se": se, "se2": se2} + "\n")
            out.write("    return r * 7 + (long)(rd * 8.0) + pair.first + pair.second * 13 + (long)(p == &pair) + bytes[3] + (long)(doubles[1] * 4.0) + cells[0] * 0 + (long)(d * 0.0);\n}\n\n")
    out.write("long (*const se_functions[])(long, long*, double) = {\n")
    for name, cname, bname in names:
        out.write("    %s,\n" % name)
    out.write("};\nconst char* const se_names[] = {\n")
    for name, cname, bname in names:
        out.write("    \"%s, %s\",\n" % (cname, bname))
    out.write("};\nconst long se_count = %d;\n" % len(names))
    out.close()

main()
