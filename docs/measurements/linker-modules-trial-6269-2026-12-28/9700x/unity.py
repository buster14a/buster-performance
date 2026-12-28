# unity.py TREE OUT: buster-ld's one-file build from the modules, its .c files in today's order
import sys
tree,out=sys.argv[1:3]
H='base string arena arena_internal lane lane_internal exit_helper exit_helper_internal os'.split()
order='link link_x86 import runtime script write options order resolve unwind converted debug convert literals gc icf place relink driver response wire daemon'.split()
import os
hs=['buster/%s.h'%h for h in H]
for m in 'inflate zstd link import runtime script response write options order resolve unwind converted debug convert literals gc icf place relink driver wire daemon'.split():
    for x in (m,m+'_internal'):
        if os.path.exists('%s/src/buster/linker/%s.h'%(tree,x)): hs.append('buster/linker/%s.h'%x)
weak=['buster/linker/inflate.h']
C=['buster/os.c','buster/arena_state.c','buster/lane_state.c','buster/arena.c','buster/lane.c','buster/exit_helper.c']
C+=['buster/linker/%s.c'%x for x in sys.argv[3].split(',')]
L=['#include <buster/linker/linker_system.h>','#include <cpuid.h>']+['#include <sys/%s.h>'%x for x in 'auxv file ioctl utsname vfs'.split()]+['#include <linux/futex.h>']
L+=['#include <%s>'%h for h in weak]
L+=['extern const char buster_start_probe[] __attribute__((weak));','extern const char buster_start_end[] __attribute__((weak));'] if False else []
L+=['#pragma clang attribute push(__attribute__((internal_linkage)), apply_to = function)','#include <buster/cpu.c>','#pragma clang attribute pop']
L+=['#pragma clang attribute push(__attribute__((internal_linkage)), apply_to = any(function, variable(is_global)))']+['#include <%s>'%h for h in hs if h not in weak]+['#pragma clang attribute pop']
L+=['#pragma clang attribute push(__attribute__((internal_linkage)), apply_to = function)']+[l for c in C for l in (['#pragma clang attribute pop','#include <%s>'%c,'#pragma clang attribute push(__attribute__((internal_linkage)), apply_to = function)'] if c.endswith('inflate.c') else ['#include <%s>'%c])]+['#pragma clang attribute pop']
L+=['#include <buster/app/ld.c>']
open(out,'w').write('\n'.join(L)+'\n')
