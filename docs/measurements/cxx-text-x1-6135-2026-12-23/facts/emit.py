"""Writes cxx_clang_facts.h from answers.json and clang's predefined macros. BUSTER is a checkout of buster."""
import json,os,re,subprocess
S='c++11 gnu++11 c++14 gnu++14 c++17 gnu++17 c++20 gnu++20 c++23 gnu++23 c++26 gnu++26'.split()
rows={}
for i,s in enumerate(S):
    for l in subprocess.run(['clang++','-std='+s,'-x','c++','-E','-dM','/dev/null'],capture_output=True,text=True).stdout.splitlines():
        t=l.rstrip('\n')[8:]
        n=t.split(' ')[0]
        if n=='__clang_version__': t='__clang_version__ "23.1.4 "'
        if n=='__VERSION__': t='__VERSION__ "Clang 23.1.4"'
        if n=='__clang_patchlevel__': t='__clang_patchlevel__ 4'
        rows[t]=rows.get(t,0)|1<<i
rows['__FLT_EVAL_METHOD__ 0']=0xfff # clang makes this one up on use, and doesn't list it
q=lambda s: s.replace('\\','\\\\').replace('"','\\"')
o=['''// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
// What clang 23.1 answers in its C++ dialects, for buster-wf-cxx to answer the same (#6135): the macros it predefines
// and its answers to __has_attribute, __has_builtin and the like. Generated from clang 23.1.8's output, by scripts that
// docs/commands/cxx.md points to. tools/wavefront/wf_cxx_check.c compares every row with the clang it is given (--facts).
//
// A row holds in the dialects of its mask: bit 0 is c++11, bit 1 gnu++11, then two bits each for 14, 17, 20, 23, 26.
#pragma once

#include <buster/base.h>

// Predefined in every dialect. __VERSION__, __clang_version__ and __clang_patchlevel__ are the pinned clang's.
static const char cxx_predefines[] =''']
allm=0xfff
common=[r for r in sorted(rows) if rows[r]==allm]
for r in common: o.append('    "#define %s\\n"'%q(r))
o[-1]+=';'
o.append('''
typedef struct CxxPredefine CxxPredefine;
struct CxxPredefine
{
    uint16_t dialects;
    const char* line;
};

static const CxxPredefine cxx_dialect_predefines[] = {''')
for r in sorted(rows):
    if rows[r]!=allm: o.append('    { 0x%03xu, "#define %s\\n" },'%(rows[r],q(r)))
o.append('};')
t=json.load(open('answers.json'))
o.append('''
// The answers that are not 0, by the query's letter (cxx_queries in cxx_macros.c) and its name, without the `__` around the
// name's parts except for a builtin's. __has_builtin has the keywords and every name in an #if of libstdc++ 13 to 15, libc++
// 18, LLVM and clang 23, Boost, Eigen, Abseil, range-v3 and a few smaller libraries: a yes is a promise to compile it. In
// strcmp's order.
typedef struct CxxAnswer CxxAnswer;
struct CxxAnswer
{
    const char* query;
    uint32_t value;
    uint16_t dialects;
};

static const CxxAnswer cxx_answers[] = {''')
n=0
for k in sorted((k for k,v in t.items() if any(v)),key=lambda k:k.encode()):
    v=t[k]; vals={x for x in v if x}
    assert len(vals)==1,(k,v)
    m=sum(1<<i for i,x in enumerate(v) if x)
    o.append('    { "%s", %uu, 0x%03xu },'%(k,vals.pop(),m)); n+=1
o.append('};')
open(os.environ['BUSTER']+'/src/buster/compiler/cxx_clang_facts.h','w').write('\n'.join(o)+'\n')
print(len(common),'common',len(rows)-len(common),'by dialect',n,'answers')
