# ninja.py R NAME SCHEME OPT: a Ninja file R/NAME/build.ninja for the trial's test program, R/NAME/compiler. Release has debug information.
# SCHEME is plain (C to object) or ir (C to text IR, and the optimizer only where that changed).
import os
import shutil
import sys

S, name, scheme, opt = sys.argv[1:5]
out = S + '/' + name
testopt = '-O0'
tables = '' if name == 'release' else '-mllvm -experimental-debug-variable-locations=false'
debug = '-g' if name == 'release' else '-gdwarf-4 -gline-tables-only -gno-call-site-info'
M = '-march=x86-64-v4 -maes -mgfni -mvaes -mavx512vbmi -mavx512vbmi2 -mavx512vpopcntdq -mavx512bitalg -mavx512vnni -mtune=znver5'
Z = ('-std=gnu17 -Isrc -fno-strict-aliasing ' + M + ' ' + tables + ' -fwrapv -funsigned-char -fno-stack-protector -Wall -Werror -DBUSTER_HOST_STATIC=1 '
     '-DBUSTER_LD_DAEMON=1 "-DBUSTER_FOREIGN_ARENA_BYTES=(1ull<<36)" -ffunction-sections ' + debug)
LLD = shutil.which('ld.lld')
LD = ('clang -static -no-pie -Wno-unused-command-line-argument -Wl,--wrap=__register_frame_info,--wrap=__deregister_frame_info '
      '-Wl,-z,max-page-size=0x200000 --ld-path=' + LLD + ' -Wl,-O0')
LIBS = '-Wl,--push-state,--as-needed -lm -Wl,--pop-state -ldl'
os.makedirs(out, exist_ok=True)
linker = [l.strip() for l in open(S + '/list-linker')]
tests = [l.strip() for l in open(S + '/list-tests')]
tools = ['src/buster/app/main.c', 'src/buster/app/tools.c', 'src/buster/tools/dev/floors_benchmark.c']
L = ['ninja_required_version = 1.10', 'flags = ' + Z]
L += ['rule pch', '  command = clang $flags $opt -x c-header $in -o $out']
L += ['rule cc', '  command = clang $flags $opt -include-pch $pch -MMD -MF $out.d -c $in -o $out', '  depfile = $out.d', '  deps = gcc']
L += ['rule fe', '  command = ' + S + '/irstep $out clang $flags $opt -include-pch $pch -MMD -MF $out.d -MT $out -Xclang -disable-llvm-passes -emit-llvm -S $in -o -',
      '  depfile = $out.d', '  deps = gcc', '  restat = 1']
L += ['rule op', '  command = clang -x ir $in ' + M + ' ' + tables + ' -fno-stack-protector -ffunction-sections $opt -Wno-unused-command-line-argument -c -o $out']
L += ['rule link', '  command = ' + LD + ' $in ' + LIBS + ' -o $out.link && cp $out.link $out']
objs = []
for o in sorted({opt, testopt, '-O1'}):
    L += ['build %s/system%s.pch: pch %s/system2.h' % (out, o, S), '  opt = %s' % o]


def add(f, o):
    b = '%s/%s' % (out, f[4:-2].replace('/', '.'))
    pch = '%s/system%s.pch' % (out, o)
    if scheme == 'ir':
        L.extend(['build %s.ll: fe %s | %s' % (b, f, pch), '  opt = %s' % o, '  pch = %s' % pch, 'build %s.o: op %s.ll' % (b, b), '  opt = %s' % o])
    else:
        L.extend(['build %s.o: cc %s | %s' % (b, f, pch), '  opt = %s' % o, '  pch = %s' % pch])
    objs.append(b + '.o')


# The longest first.
cost = {}
for l in open(S + '/costs'):
    cost[l.split()[1]] = float(l.split()[0])
for f in sorted(linker, key=lambda f: -cost.get(f, 0)):
    add(f, opt)
for f in tools:
    add(f, '-O1' if 'floors' in f and name != 'release' else opt)
for f in sorted(tests, key=lambda f: -cost.get(f, 0)):
    add(f, testopt)
stub = out + '/stub.c'
with open(stub, 'w') as s:
    s.write('#include <stdio.h>\n')
    for x in 'lane_benchmark import_benchmark executable_benchmark foreign_benchmark link_benchmark'.split():
        s.write('int run_%s(int c, char** v);\nint run_%s(int c, char** v) { (void)c; (void)v; puts("not in this build"); return 1; }\n' % (x, x))
L += ['build %s/stub.o: cc %s | %s/system%s.pch' % (out, stub, out, opt), '  opt = %s' % opt, '  pch = %s/system%s.pch' % (out, opt)]
objs.append(out + '/stub.o')
L += ['build %s/compiler: link %s' % (out, ' '.join(objs)), 'default %s/compiler' % out]
with open(out + '/build.ninja', 'w') as s:
    s.write('\n'.join(L) + '\n')
