#!/usr/bin/env python3
"""Several units in one command (-c a.c b.c ...: the lane's persistent cache) versus each unit alone:
the objects must be the same bytes.  usage: genmulti.py SEED COUNT [extra flags]"""
import sys, random, os, subprocess, shutil
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import h

CFG = ['CFG_A', 'CFG_B', 'CFG_C', 'CFG_D']


def header(r, i, nh, deep=True):
    """header hI.h"""
    g = r.choice(['guard', 'guard', 'once', 'none', 'guard_if'])
    s = ''
    body = ''
    name = 'h%d' % i
    # includes of lower-numbered headers
    if deep:
        for j in range(i):
            if r.random() < 0.25:
                body += r.choice(['#include "h%d.h"\n', '#include <h%d.h>\n', '#include "inc/../h%d.h"\n', '#include "./h%d.h"\n']) % j
    parts = r.sample(range(16), r.randint(2, 7))
    for p in parts:
        c = r.choice(CFG)
        c2 = r.choice(CFG)
        if p == 0:
            body += '#ifdef %s\n#define %s_V 1\n#else\n#define %s_V 2\n#endif\n' % (c, name.upper(), name.upper())
        elif p == 1:
            body += '#if defined(%s) && !defined(%s)\ntypedef long %s_t;\n#elif defined(%s)\ntypedef short %s_t;\n#else\ntypedef char %s_t;\n#endif\n' % (c, c2, name, c2, name, name)
        elif p == 2:
            body += '#ifndef %s_LEVEL\n#define %s_LEVEL %s\n#endif\nstatic inline int %s_level(void) { return %s_LEVEL; }\n' % (c, c, r.randint(1, 9), name, c)
        elif p == 3:
            body += 'enum { %s_COUNTER = __COUNTER__, %s_LINE = __LINE__, %s_INC = __INCLUDE_LEVEL__ };\n' % (name, name, name)
        elif p == 4:
            body += 'static inline const char *%s_file(void) { return __FILE__; }\nstatic inline const char *%s_base(void) { return __BASE_FILE__; }\n' % (name, name)
        elif p == 5:
            body += '#pragma pack(push, %s)\nstruct %s_p { char a; long b; };\n#pragma pack(pop)\n' % (r.choice(['1', '2', '4']), name)
        elif p == 6:
            body += '#define %s_F(x) ((x) + %s + (%s))\n' % (name.upper(), r.randint(1, 100), 'CFG_N' if r.random() < 0.5 else '0')
        elif p == 7:
            body += '#ifdef %s\n#undef %s\n#define %s_SAW 1\n#else\n#define %s %d\n#endif\n' % (c, c, name.upper(), c, r.randint(1, 5))
        elif p == 8:
            body += 'struct %s_s { int x; %s y; };\nint %s_ext(struct %s_s *);\n' % (name, r.choice(['int', 'long', 'char', 'UT']), name, name)
        elif p == 9:
            body += '#if __has_include("opt_%s.h")\n#include "opt_%s.h"\n#endif\n' % (name, name)
        elif p == 10:
            body += '#ifdef UT_SIZE\nstatic inline int %s_ut(void) { return UT_SIZE + (int)sizeof(UT); }\n#endif\n' % name
        elif p == 11:
            body += 'extern int %s_tentative;\n#if CFG_N > 2\nstatic int %s_static = CFG_N;\n#endif\n' % (name, name)
        elif p == 12:
            body += '#pragma push_macro("CFG_N")\n#undef CFG_N\n#define CFG_N 77\nenum { %s_n = CFG_N };\n#pragma pop_macro("CFG_N")\n' % name
        elif p == 13:
            body += '#define %s_STR(x) #x\n#define %s_XSTR(x) %s_STR(x)\nstatic inline const char *%s_cfg(void) { return %s_XSTR(%s) %s_XSTR(CFG_N); }\n' % ((name.upper(),) * 3 + (name, name.upper(), c, name.upper()))
        elif p == 14:
            body += 'typedef struct %s_fwd %s_fwd;\ntypedef %s_fwd *%s_ptr;\n#ifdef %s\nstruct %s_fwd { int z; };\n#endif\n' % ((name,) * 4 + (c, name))
        elif p == 15:
            body += '#ifndef SHARED_ONCE\n#define SHARED_ONCE %d\nstatic inline int shared_once(void) { return SHARED_ONCE; }\n#endif\n' % i
    G = name.upper() + '_H'
    if g == 'guard':
        s = '#ifndef %s\n#define %s\n%s#endif\n' % (G, G, body)
    elif g == 'guard_if':
        s = '#if !defined(%s)\n#define %s\n%s#endif /* %s */\n' % (G, G, body, G)
    elif g == 'once':
        s = '#pragma once\n' + body
    else:
        # unguarded: only safe pieces (macros that can be redefined identically)
        s = '#ifndef %s\n#define %s\n%s#endif\n#undef %s_TAIL\n#define %s_TAIL __LINE__\n' % (G, G, body, name.upper(), name.upper())
    return s


def unit(r, u, nh):
    s = ''
    for c in CFG:
        if r.random() < 0.35:
            s += '#define %s%s\n' % (c, r.choice(['', ' 1', ' 2']))
    s += '#define CFG_N %d\n' % r.choice([0, 1, 2, 3, 5])
    if r.random() < 0.5:
        t = r.choice(['int', 'long', 'char', 'short'])
        s += 'typedef %s UT;\n#define UT_SIZE %d\n' % (t, r.randint(1, 9))
    else:
        s += 'typedef int UT;\n'
    hs = [i for i in range(nh) if r.random() < 0.6]
    r.shuffle(hs)
    for i in hs:
        s += r.choice(['#include "h%d.h"\n', '#include "h%d.h"\n', '#include <h%d.h>\n', '#include "./h%d.h"\n']) % i
        if r.random() < 0.15:
            s += '#undef CFG_N\n#define CFG_N %d\n' % r.randint(0, 6)
        if r.random() < 0.1:
            c = r.choice(CFG)
            s += '#undef %s\n' % c
        if r.random() < 0.1:
            s += '#include "h%d.h"\n' % r.choice(hs)
    s += 'int printf(const char *, ...);\nint u%d(void) {\n  int t = 0;\n' % u
    for i in range(nh):
        n = 'h%d' % i
        N = n.upper()
        s += '#ifdef %s_V\n  t += %s_V;\n#endif\n' % (N, N)
        s += '#ifdef %s_H\n' % N
        s += '#ifdef %s_F\n  t += %s_F(%d);\n#endif\n#ifdef %s_SAW\n  t += 1000;\n#endif\n#ifdef %s_TAIL\n  t += %s_TAIL;\n#endif\n' % (N, N, i, N, N, N)
        s += '#endif\n'
    for c in CFG:
        s += '#ifdef %s\n  t += 3 + sizeof(#%s) * 0;\n#endif\n#ifdef %s_LEVEL\n  t += %s_LEVEL;\n#endif\n' % (c, 'x', c, c)
    s = s.replace(' + sizeof(#x) * 0', '')
    s += '#ifdef SHARED_ONCE\n  t += shared_once();\n#endif\n'
    s += '  t += __COUNTER__ * 100000 + __LINE__;\n  return t;\n}\n'
    return s


def project(seed):
    r = random.Random(seed)
    nh = r.randint(2, 7)
    nu = r.randint(2, 6)
    files = {}
    for i in range(nh):
        files['h%d.h' % i] = header(r, i, nh)
        if r.random() < 0.3:
            files['opt_h%d.h' % i] = '#define OPT_%d 1\nstatic inline int opt_%d(void) { return %d; }\n' % (i, i, i)
    files['inc/keep'] = ''
    units = []
    for u in range(nu):
        files['u%d.c' % u] = unit(r, u, nh)
        units.append('u%d.c' % u)
    # sometimes the same unit text twice (a snapshot's best case) and a unit that includes another
    if r.random() < 0.4:
        files['v0.c'] = files['u0.c'].replace('int u0(void)', 'int v0(void)')
        units.append('v0.c')
    if r.random() < 0.3:
        r.shuffle(units)
    return files, units


def run_project(seed, extra, wd):
    files, units = project(seed)
    if os.path.isdir(wd):
        shutil.rmtree(wd)
    os.makedirs(wd)
    for k, v in files.items():
        h.wr(os.path.join(wd, k), v)
    os.makedirs(os.path.join(wd, 'single'))
    flags = ['-I.'] + extra
    rc, _, err = h.run([h.B, '-c'] + flags + units, wd, {'BUSTER_TEST_TAPE_BAILS': os.path.join(wd, 'bails')}, timeout=60)
    bails = open(os.path.join(wd, 'bails')).read() if os.path.exists(os.path.join(wd, 'bails')) else ''
    res = []
    for u in units:
        o = u[:-2] + '.o'
        rc1, _, err1 = h.run([h.B, '-c'] + flags + [u, '-o', 'single/' + o], wd, {'BUSTER_TEST_TAPE_BAILS': os.path.join(wd, 'bails1')})
        a = open(os.path.join(wd, o), 'rb').read() if os.path.exists(os.path.join(wd, o)) else None
        b = open(os.path.join(wd, 'single', o), 'rb').read() if os.path.exists(os.path.join(wd, 'single', o)) else None
        if a != b:
            res.append('%s differs (multi %s, single %s)' % (u, 'none' if a is None else len(a), 'none' if b is None else len(b)))
    b1 = open(os.path.join(wd, 'bails1')).read() if os.path.exists(os.path.join(wd, 'bails1')) else ''
    return rc, err, res, len(units), bails.count('\n'), b1.count('\n')


def main():
    seed = int(sys.argv[1])
    count = int(sys.argv[2])
    extra = sys.argv[3:]
    wd = os.path.join(h.SCR, 'pp-w', 'multi-%d' % os.getpid())
    bad = 0
    nunits = nleft = nleft1 = 0
    for s in range(seed, seed + count):
        rc, err, res, nu, nb, nb1 = run_project(s, extra, wd)
        nunits += nu
        nleft += nb
        nleft1 += nb1
        if res or rc != 0 or err:
            bad += 1
            print('seed', s, 'rc', rc, res, err[:200], flush=True)
            dst = os.path.join(h.HERE, 'fail', 'multi', 'seed%d' % s)
            if os.path.isdir(dst):
                shutil.rmtree(dst)
            shutil.copytree(wd, dst)
    print('projects %d, units %d (left: %d in the command, %d alone), bad %d' % (count, nunits, nleft, nleft1, bad))


if __name__ == '__main__':
    main()
