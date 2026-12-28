import re,os
def edit(p,pairs):
    t=open(p).read()
    for a,b in pairs:
        assert t.count(a)==1,(p,t.count(a),a[:80]); t=t.replace(a,b)
    open(p,'w').write(t)
SYS='''#pragma once
#ifndef _GNU_SOURCE
#define _GNU_SOURCE
#endif
#include <buster/base.h>
'''+''.join('#include <%s>\n'%h for h in 'ctype.h dirent.h elf.h errno.h fcntl.h glob.h inttypes.h limits.h poll.h pthread.h sched.h signal.h stdarg.h stdbool.h stddef.h stdint.h stdio.h stdlib.h string.h sys/mman.h sys/prctl.h sys/random.h sys/resource.h sys/socket.h sys/stat.h sys/statfs.h sys/syscall.h sys/types.h sys/uio.h sys/un.h sys/wait.h time.h unistd.h x86intrin.h'.split())+'#include <buster/isa.h>\n'
open('src/buster/linker/linker_system.h','w').write(SYS)
open('src/buster/string.h','a').write('''
#define BUSTER_COMPILE_TIME_STRING_LENGTH(literal) (sizeof(literal) - 1)
#define BUSTER_S8_INIT(literal) { .pointer = (char*)(literal), .length = BUSTER_COMPILE_TIME_STRING_LENGTH(literal) }
#define BUSTER_S8(literal) ((String8)BUSTER_S8_INIT(literal))
''')
# buster-ld's entry: headers instead of the files
p='src/buster/app/ld.c'; t=open(p).read()
a=t.index('#ifndef _GNU_SOURCE'); b=t.index('#if defined(BUSTER_HOST_STATIC) && BUSTER_HOST_STATIC\nvoid __wrap___register')
t=t[:a]+'''#include <buster/linker/linker_system.h>
#include <buster/cpu.h>
#include <buster/string.h>
#include <buster/arena.h>
#include <buster/lane.h>
#include <buster/exit_helper.h>
#include <buster/linker/link.h>
#include <buster/linker/resolve.h>
#include <buster/linker/driver.h>
#include <buster/linker/response.h>
#include <buster/linker/wire.h>
#include <buster/linker/daemon.h>

'''+t[b:]
open(p,'w').write(t)
open('src/tests/paths.h','a').write('''
// The compiler driver the tests run as their reference: clang, which also builds this compiler.
#define BUSTER_TEST_CC "clang"
''')
import glob
t=open('src/buster/linker/linker_system.h').read(); t+=''.join('#include <%s>\n'%h for h in 'spawn.h sys/time.h sys/ptrace.h sys/inotify.h sys/sendfile.h linux/magic.h'.split()); open('src/buster/linker/linker_system.h','w').write(t)
for n in ('foreign_test_lanes','executable_test_lane_counts','foreign_corpus_relocation_sections'):
    c=[p for p in glob.glob('src/tests/linker/*.c') if re.search(r'^(?!extern).*\b%s\[\] ='%n,open(p).read(),re.M)][0]
    body=re.search(r'\b%s\[\] =\s*\{(.*?)\};'%n,open(c).read(),re.S).group(1); count=len([x for x in re.sub(r'//.*','',body).split(',') if x.strip()])
    h=c[:-2]+'.h'; x=open(h).read(); assert x.count(n+'[];')==1; open(h,'w').write(x.replace(n+'[];','%s[%d];'%(n,count)))
for p in glob.glob('src/tests/linker/*.c'):
    x=open(p).read(); y=x
    if 'BUSTER_NO_SANITIZER_INSTRUMENTATION' in x: y=y.replace('#include <buster/arena.h>','#include <buster/arena.h>\n#include <buster/arena_internal.h>',1)
    if 'lane_test_process_cores' in x: y=y.replace('#include <tests/paths.h>','#include <tests/paths.h>\n#include <tests/cores.h>',1)
    if x!=y: open(p,'w').write(y)
for n in ('FOREIGN_CORPUS_SKIPPED','FOREIGN_CORPUS_NOTICED'):
    c=[p for p in glob.glob('src/tests/linker/*.c') if re.search(r'^    %s = \d+'%n,open(p).read(),re.M)][0]; x=open(c).read()
    m=re.search(r'\nenum\n\{\n(?:(?!\};).)*?    %s = \d+.*?\n\};\n'%n,x,re.S); open(c,'w').write(x[:m.start()]+x[m.end():])
    h=c[:-2]+'.h'; y=open(h).read(); i=y.rindex('#include'); i=y.index('\n',i)+1; open(h,'w').write(y[:i]+m.group(0)+y[i:])
# main.c: one unit, with headers instead of the linker's and the tests' files. The tools and their tests stand in a unit of their own.
t=open('src/buster/app/main.c').read()
a=t.index('int run_floors_input_tests(void);'); b=t.index('// Runs the command argv[1] names if it is one of this unit')
body=t[b:]
body=re.sub(r'BUSTER_IN_UNIT\(BUSTER_UNIT_\w+\)','1',body)
body=body.replace('#if BUSTER_UNIT == BUSTER_UNIT_DRIVER\n','#if 1\n').replace('#elif BUSTER_UNIT == BUSTER_UNIT_LINK\n','#elif 0\n').replace('#elif BUSTER_UNIT == BUSTER_UNIT_EXECUTABLE\n','#elif 0\n').replace('#elif BUSTER_UNIT == BUSTER_UNIT_DYNAMIC\n','#elif 0\n')
body=re.sub(r'    if \(!found\)\n    \{\n        result = main_unit_\w+\(argc, argv, &found\);\n    \}\n','',body)
body=body.replace('main_foreign_link_command(','run_foreign_link(')
head='''// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#include <buster/linker/linker_system.h>
#include <buster/string.h>
#include <buster/arena.h>
#include <buster/lane.h>
#include <buster/exit_helper.h>
#include <buster/linker/driver.h>
#include <tests/test.h>
'''+''.join('#include <tests/linker/%s.h>\n'%x for x in 'link import write inflate zstd resolve corpus'.split() if os.path.exists('src/tests/linker/%s.h'%x))+'''
'''+''.join('int run_%s(int argc, char** argv);\n'%x for x in 'lane_benchmark import_benchmark executable_benchmark foreign_benchmark link_benchmark floors_benchmark check_call_graph call_graph_tests profile_command profile_tests parallel_command parallel_tests'.split())+'int run_floors_input_tests(void);\n\n'
open('src/buster/app/main.c','w').write(head+body)
open('src/buster/app/tools.c','w').write('''// The tools of build/compiler and their tests, a unit of their own in the trial.
#include <buster/linker/linker_system.h>
#include <buster/string.h>
#include <buster/arena.h>
#include <buster/lane.h>
#include <tests/paths.h>
#include <tests/test.h>
#include <tests/cores.h>
int run_check_call_graph(int argc, char** argv); int run_call_graph_tests(int argc, char** argv); int run_profile_command(int argc, char** argv); int run_profile_tests(int argc, char** argv);
int run_parallel_command(int argc, char** argv); int run_parallel_tests(int argc, char** argv);
#include <buster/tools/dev/call_graph.c>
#include <tests/tools/dev/call_graph.c>
#include <buster/tools/dev/profile.c>
#include <tests/tools/dev/profile.c>
#include <buster/tools/dev/parallel.c>
#include <tests/tools/dev/parallel.c>
''')
for p in ('src/buster/tools/dev/call_graph.c','src/tests/tools/dev/call_graph.c','src/buster/tools/dev/profile.c','src/tests/tools/dev/profile.c','src/buster/tools/dev/parallel.c','src/tests/tools/dev/parallel.c'):
    x=open(p).read(); y=re.sub(r'^static (int run_(?:check_call_graph|call_graph_tests|profile_command|profile_tests|parallel_command|parallel_tests)\()',r'\1',x,flags=re.M)
    if x!=y: open(p,'w').write(y)
# The benchmarks include headers. In Release each is a one-file unit with the modules that it measures.
for b in 'lane write import link resolve floors'.split():
    p='src/buster/tools/dev/%s_benchmark.c'%b; t=open(p).read()
    t=t.replace('#include <buster/base_unity.c>\n','#include <buster/linker/linker_system.h>\n'+''.join('#include <buster/%s.h>\n'%h for h in 'string os arena arena_internal lane lane_internal exit_helper'.split()))
    t=re.sub(r'#include <buster/linker/(\w+)\.c>\n',lambda m:'#include <buster/linker/%s.h>\n'%m.group(1)+('#include <buster/linker/%s_internal.h>\n'%m.group(1) if os.path.exists('src/buster/linker/%s_internal.h'%m.group(1)) else ''),t)
    t=t.replace('#include <tests/linker/link_program.c>','#include <tests/linker/link_program.h>')
    open(p,'w').write(t)
for b in 'write import link resolve floors'.split():
    p='src/buster/tools/dev/%s_benchmark.c'%b; t=open(p).read()
    m=re.search(r'(?:typedef struct String8 String8;\n)?struct String8\n\{.*?\};\n',t,re.S); assert m,p; t=t[:m.start()]+t[m.end():]
    t=re.sub(r'^#define (BUSTER_S8|BUSTER_S8_INIT|BUSTER_COMPILE_TIME_STRING_LENGTH)\b.*\n','',t,flags=re.M)
    open(p,'w').write(t)
for p in glob.glob('src/tests/linker/*.h')+glob.glob('src/tests/*.h'):
    t=open(p).read(); u=re.sub(r'^extern char\*\* environ;\n','',t,flags=re.M)
    if u!=t: open(p,'w').write(u)
