#!/usr/bin/env python3
# gen.py SEED NFILES OUTDIR : writes headers into OUTDIR/hd (fixed) and files u0.c..uN.c
import random, sys, os
seed=int(sys.argv[1]); n=int(sys.argv[2]); out=sys.argv[3]
R=random.Random(seed)
os.makedirs(out+'/hd/sub',exist_ok=True)
H={}
H['h0.h']='int h0_f(void);\nstatic inline int h0_g(void){return 1;}\n#define H0_VAL 100\n'
H['h1.h']='#ifdef MODE\n#define H1_VAL (MODE + 1000)\n#else\n#define H1_VAL (-1)\n#endif\n'
H['h2.h']='#if defined(A) && A > 1\n#define H2_VAL 22\n#elif defined A\n#define H2_VAL 21\n#else\n#define H2_VAL 20\n#endif\n'
H['h3.h']='#ifndef VAL\n#define VAL 7\n#endif\nstatic int h3v = VAL;\n#define H3_VAL h3v\n'
H['h4.h']='#define H4CAT_(a,b) a##b\n#define H4CAT(a,b) H4CAT_(a,b)\nenum { H4CAT(h4_, SUFFIX) = 40, h4_x = 41, h4_y = 42 };\n#define H4_VAL (h4_x + h4_y)\n'
H['h5.h']='#undef MODE\n#define MODE 9\n#define H5_VAL 50\n'
H['h6.h']='static const char *h6f = __FILE__;\nstatic const char *h6b = __BASE_FILE__;\nstatic int h6c = __COUNTER__;\nstatic int h6l = __INCLUDE_LEVEL__;\nstatic int h6n = __LINE__;\n#define H6_VAL (h6c * 1000 + h6l * 100 + h6n + (h6b[1] - \'0\') * 100000 + (h6f[0]))\n'
H['h7.h']='#ifndef H7_H\n#define H7_H\n#define H7_VAL 70\nstatic int h7v = 1;\n#endif\n'
H['h8.h']='#pragma once\n#include "h1.h"\n#define H8_VAL (H1_VAL * 2)\n'
H['h9.h']='#if __has_include("sub/s1.h")\n#include "sub/s1.h"\n#endif\n#ifdef __has_include\n#define H9_VAL (S1_VAL + 1)\n#endif\n'
H['sub/s1.h']='#ifdef A\n#define S1_VAL (A * 3)\n#else\n#define S1_VAL 90\n#endif\n'
H['h10.h']='#define H10STR_(x) #x\n#define H10STR(x) H10STR_(x)\nstatic const char h10s[] = H10STR(MODE);\n#define H10_VAL (h10s[0] + (int)sizeof h10s)\n'
H['h11.h']='#define H11_USE() (A + B)\n#define H11_DEFER 1\n'
H['h12.h']='typedef T h12_t;\n#define H12_VAL ((int)sizeof(h12_t))\n'
H['h13.h']='#ifndef REPEAT\n#define REPEAT 0\n#endif\n#if REPEAT < 2\n#undef H13_N\n#if REPEAT == 0\n#define H13_N 130\n#else\n#define H13_N 131\n#endif\n#endif\n#define H13_VAL H13_N\n'
H['h14.h']='#define MODE2 MODE\n#ifdef MODE2\n#define H14_VAL 140\n#endif\n#define H14_LATE MODE2\n'
H['h15.h']='#if A + 0 == 3\n#define H15_VAL 153\n#elif B - 0 > 4\n#define H15_VAL 154\n#else\n#define H15_VAL 150\n#endif\n'
H['h16.h']='#ifdef NDEBUG\n#define H16_VAL 161\n#else\n#define H16_VAL 160\n#endif\nstruct h16 { int a; char b[SIZE + 1]; };\n#define H16_SZ ((int)sizeof(struct h16))\n'
H['h17.h']='#define SIZE 5\n#define H17_VAL 170\n'
H['h18.h']='#include "h17.h"\n#include "h16.h"\n#define H18_VAL (H16_SZ)\n'
H['h19.h']='#define DEFD defined(MODE)\n#if DEFD\n#define H19_VAL 191\n#else\n#define H19_VAL 190\n#endif\n'
H['h20.h']='#pragma push_macro("A")\n#undef A\n#define A 77\nstatic int h20v = A;\n#pragma pop_macro("A")\n#define H20_VAL h20v\n'
for k,v in H.items():
    open(out+'/hd/'+k,'w').write(v)
names=[k for k in H if not k.startswith('sub/')]
defs=['MODE','A','B','VAL','SUFFIX','H7_H','T','REPEAT','NDEBUG','SIZE','UNUSED1','UNUSED2','H0_VAL','h4_x','h3v','int','MODE2','_GNU_SOURCE']
vals={'MODE':['1','2','3','','(4)','A','MODE'],'A':['1','2','3','B','0x3',''],'B':['5','4','A',''],'VAL':['8','MODE','9'],
 'SUFFIX':['q','z','x_'],'H7_H':['','1'],'T':['long','short','char','int'],'REPEAT':['0','1','2'],'NDEBUG':['','1'],'SIZE':['3','4','11'],
 'UNUSED1':['1','foo',''],'UNUSED2':['2'],'H0_VAL':['101'],'h4_x':['h4_y'],'h3v':['h3v2'],'int':['long'],'MODE2':['5'],'_GNU_SOURCE':['','1']}
sysh=['<stddef.h>','<limits.h>','<stdint.h>','<assert.h>','<string.h>','<stdio.h>','<errno.h>']
def preamble():
    L=[]; inc=[]
    k=R.randint(0,7)
    for _ in range(k):
        r=R.random()
        if r<0.45:
            d=R.choice(defs)
            if d in ('int','T','h3v','h4_x') and R.random()<0.7: d='MODE'
            v=R.choice(vals[d])
            sp=R.choice([' ','  ','\t'])
            L.append('#define %s%s%s'%(d,sp if v else '',v))
        elif r<0.85:
            h=R.choice(names)
            form=R.choice(['"%s"','"%s"','<%s>','"./%s"','"hd/../hd/%s"' ])
            if form.startswith('"hd'): L.append('#include "../hd/%s"'%h) if False else L.append('#include "%s"'%h)
            else: L.append('#include '+form%h)
            inc.append(h)
        elif r<0.90:
            L.append('#include '+R.choice(sysh))
        elif r<0.94:
            L.append('#undef '+R.choice(defs))
        elif r<0.97:
            L.append(R.choice(['','// c','/* c */','#pragma once','# define  MODE /* x */ 6','#define A \\\n 2']))
        else:
            L.append(R.choice(['int early_%d;'%R.randint(0,3),'#if 1\n#define B 6\n#endif','#ifndef A\n#define A 4\n#endif']))
    return L
def body(i):
    L=['int printf(const char*, ...);']
    L.append('#ifndef T\n#define T_UNDEF 1\n#endif')
    L.append('void dump(void) {')
    for j in range(21):
        m='H%d_VAL'%j
        L.append('#ifdef %s\n  printf("%s=%%d\\n", (int)(%s));\n#endif'%(m,m,m))
    for m in ['MODE','A','B','VAL','REPEAT','SIZE','MODE2','H14_LATE','H16_SZ']:
        L.append('#ifdef %s\n  printf("%s=[%%s]\\n", XS(%s));\n#endif'%(m,m,m))
    L.append('#if defined H11_DEFER && defined A && defined B\n  printf("H11=[%s]\\n", XS(H11_USE()));\n#endif')
    L.append('#ifdef NDEBUG\n  printf("NDEBUG\\n");\n#endif')
    L.append('#ifdef H7_H\n  printf("H7_H\\n");\n#endif')
    L.append('#ifdef assert\n  printf("assert=[%s]\\n", XS(assert(1)));\n#endif')
    L.append('  printf("counter=%d line=%d file=%s\\n", __COUNTER__, __LINE__, __FILE__);')
    L.append('}')
    return ['#define XS_(x) #x','#define XS(x) XS_(x)']+L
prev=[]
def mutate(P):
    P=list(P)
    for _ in range(R.choice([0,1,1,1,2])):
        r=R.random()
        if r<0.3 and P:
            P[R.randrange(len(P))]=preamble1()
        elif r<0.5 and P:
            del P[R.randrange(len(P))]
        elif r<0.8:
            P.insert(R.randint(0,len(P)),preamble1())
        elif len(P)>1:
            a=R.randrange(len(P)); b=R.randrange(len(P)); P[a],P[b]=P[b],P[a]
    return P
def preamble1():
    while True:
        x=preamble()
        if x: return x[0]
for i in range(n):
    if prev and R.random()<0.7: P=mutate(R.choice(prev))
    else: P=preamble()
    prev.append(P)
    # sometimes reuse a previous file's preamble with one change
    open(out+'/u%d.c'%i,'w').write('\n'.join(P+body(i))+'\n')
