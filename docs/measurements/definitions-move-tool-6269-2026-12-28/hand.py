# The first edits by hand of 3b, on the tree after `apply --staged`: what clang needs to parse it.
import sys
def edit(p,*rs):
    t=open(p).read()
    for a,b in rs:
        assert t.count(a)==1,(p,t.count(a),a[:80]); t=t.replace(a,b)
    open(p,'w').write(t)
PUSH='#pragma clang attribute push(__attribute__((internal_linkage)), apply_to = %s)\n'; POP='#pragma clang attribute pop\n'; BOTH='any(function, variable(is_global))'
CPU='#include <cpuid.h>\n'+PUSH%BOTH+'#include <buster/cpu.h>\n'+POP+PUSH%'function'+'#include <buster/cpu.c>\n'+POP
edit('src/buster/app/cc_start.c',('#include <buster/cpu.c>\n',CPU))
edit('src/buster/app/ld.c',('#include <buster/cpu.c>\n',CPU))
edit('src/tests/compiler/driver.c',('#include <buster/cpu.c>\n',CPU))
edit('src/buster/compiler/engine.h',('#include <buster/os.h>\n',PUSH%BOTH+'#include <buster/os.h>\n'+POP))
edit('src/buster/compiler/unit.c',('#include <buster/compiler/number.c>\n','#include <buster/os.c>\n#include <buster/compiler/number.c>\n'))
open('src/buster/base_unity.c','w').write('''// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
//
// The base's modules in a program that is one file, until Mod 4 brings the build table (docs/modules.md, "Programs that are still one file"). Their
// names stay inside the program, so clang sees them as it sees `static`. build/compiler's units share arena's and lane's state: only the driver's unit
// defines it.
#pragma once

#include <assert.h>
#include <cpuid.h>
#include <elf.h>
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <linux/futex.h>
#include <pthread.h>
#include <sched.h>
#include <signal.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/auxv.h>
#include <sys/file.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <sys/prctl.h>
#include <sys/resource.h>
#include <sys/stat.h>
#include <sys/syscall.h>
#include <sys/uio.h>
#include <sys/utsname.h>
#include <sys/vfs.h>
#include <time.h>
#include <unistd.h>
#include <x86intrin.h>
#include "base.h"

#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wunused-function"
#pragma clang diagnostic ignored "-Wunused-variable"

#if defined(BUSTER_UNIT)
'''+PUSH%'function'+'''#include "arena_internal.h"
#include "lane_internal.h"
'''+POP+'''#else
'''+PUSH%BOTH+'''#include "arena_internal.h"
#include "lane_internal.h"
'''+POP+'''#endif
'''+PUSH%BOTH+'''#include "exit_helper_internal.h"
'''+POP+'''
#if !defined(BUSTER_UNIT) || BUSTER_UNIT == BUSTER_UNIT_DRIVER
#include "arena_state.c"
#include "lane_state.c"
#endif

'''+PUSH%'function'+'''#include "arena.c"
#include "lane.c"
#include "exit_helper.c"
'''+POP+'''#pragma clang diagnostic pop
''')
edit('src/buster/app/main.c',('#include <buster/base_unity.c>\n','''#if BUSTER_IN_UNIT(BUSTER_UNIT_DRIVER) && defined(BUSTER_HOST_STATIC) && BUSTER_HOST_STATIC
#define BUSTER_START_DATA __attribute__((section(".bss.buster_start"), aligned(64)))
#endif
#include <buster/base_unity.c>
#if BUSTER_IN_UNIT(BUSTER_UNIT_DRIVER)
// How many threads the process has created, for a test that asks (BUSTER_TEST_THREADS).
static __attribute__((destructor)) void lane_threads_report(void)
{
    const char* path = getenv("BUSTER_TEST_THREADS");
    FILE* file = path != 0 ? fopen(path, "w") : 0;
    if (file != 0)
    {
        fprintf(file, "%llu\\n", (unsigned long long)__atomic_load_n(&lane_process.threads_created, __ATOMIC_RELAXED));
        fclose(file);
    }
}
#endif
'''))
# the test switch becomes two
edit('src/buster/lane.h',('''    bool no_threads;
    bool arena_limited;
    uint64_t arena_limit;
};''','''    bool no_threads;
};'''))
edit('src/buster/arena_internal.h',('bool arena_test_reservation_allowed(uint64_t bytes);\n','''bool arena_test_reservation_allowed(uint64_t bytes);
// An injected limit, the process's rather than a thread's: lanes reserve their arenas on their own threads. A test sets it before the lanes start and
// puts it back after they end.
typedef struct ArenaTestResources ArenaTestResources;
struct ArenaTestResources
{
    bool limited;
    uint64_t limit;
};
extern ArenaTestResources arena_test_resources;
'''))
s=open('src/buster/arena_state.c').read(); open('src/buster/arena_state.c','w').write(s+'\n#if BUSTER_SANITIZER_RESOURCES\nArenaTestResources arena_test_resources;\n#endif\n')
s=open('src/buster/arena.c').read().replace('lane_test_resources.arena_limited','arena_test_resources.limited').replace('lane_test_resources.arena_limit','arena_test_resources.limit'); open('src/buster/arena.c','w').write(s)
for p in('src/tests/lane.c','src/tests/lane_resources.c'):
    s=open(p).read().replace('lane_test_resources.arena_limited','arena_test_resources.limited').replace('lane_test_resources.arena_limit','arena_test_resources.limit'); open(p,'w').write(s)
# the table
import re
p='src/buster/tools/ci/modules.txt'; t=open(p).read()
t=re.sub(r'(?m)^moves (sha256|file|arena|base|exit_helper) +src/buster/(lane\.c|tools/dev/performance/core\.c).*\n','',t)
a=t.index('module string '); b=t.index('\n',t.index('module exit_helper'))+1
t=t[:a]+'''module string      src/buster/string.h src/buster/string.c
module sha256      src/buster/sha256.h src/buster/sha256.c
module json        src/buster/json.h src/buster/json.c
module isa         src/buster/isa.h
module cpu         src/buster/cpu.h src/buster/cpu.c
module os          src/buster/os.h src/buster/os.c
module file        src/buster/file.h src/buster/file.c
module arena       src/buster/arena.h src/buster/arena_internal.h src/buster/arena_state.c src/buster/arena.c
module lane        src/buster/lane.h src/buster/lane_internal.h src/buster/lane_state.c src/buster/lane.c
module exit_helper src/buster/exit_helper.h src/buster/exit_helper_internal.h src/buster/exit_helper.c
'''+t[b:]
t=t.replace('\noutside src/buster/app/cc_start.c\n','\noutside src/buster/app/cc_start.c src/buster/base_unity.c\n').replace('module engine      src/buster/compiler/engine.h\n','module engine      src/buster/compiler/engine.h src/buster/compiler/os_names.h\n')
open(p,'w').write(t)
