# release.py R NAME: a Ninja file for Release's linker side: the test program of modules, buster-ld and the benchmarks as one-file units.
import os
import re
import shutil
import subprocess
import sys

S, name = sys.argv[1:3]
out = S + '/' + name
subprocess.run([sys.executable, '-I', S + '/ninja.py', S, name, 'plain', '-O3'], check=True)
text = open(out + '/build.ninja').read()
order = 'link,import,runtime,script,write,write_impl,inflate,zstd,order,resolve,unwind,gc,convert_unwind,debug_strings,debug,convert_lanes,convert,icf,gc_link,literals_constants,literals,relink,options,place,driver,response,daemon_merged,daemon'
subprocess.run([sys.executable, '-I', S + '/unity.py', S + '/tree', out + '/unity-ld.c', order], check=True)
BASE = ['buster/os.c', 'buster/arena_state.c', 'buster/lane_state.c', 'buster/arena.c', 'buster/lane.c', 'buster/exit_helper.c']
UNITS = {'lane': [], 'import': ['link', 'import', 'runtime', 'inflate'], 'link': ['link', 'import', 'runtime', 'script', 'write', 'write_impl', 'inflate'],
         'write': ['link', 'import', 'runtime', 'script', 'write', 'write_impl', 'inflate'], 'resolve': ['link', 'import', 'runtime', 'order', 'resolve', 'inflate']}
on = '#pragma clang attribute push(__attribute__((internal_linkage)), apply_to = %s)'
off = '#pragma clang attribute pop'
add = []
objects = []
for unit, modules in UNITS.items():
    heads = ['buster/%s.h' % h for h in 'base string os arena arena_internal lane lane_internal exit_helper exit_helper_internal'.split()]
    for m in modules:
        for x in (m, m + '_internal'):
            if os.path.exists('%s/tree/src/buster/linker/%s.h' % (S, x)) and m != 'inflate':
                heads.append('buster/linker/%s.h' % x)
    if modules:
        heads.append('tests/linker/link_program.h')
    L = ['#include "%s/system2.h"' % S, '#include <buster/linker/linker_system.h>'] + (['#include <buster/linker/inflate.h>'] if modules else [])
    L += [on % 'any(function, variable(is_global))'] + ['#include <%s>' % h for h in heads] + [off]
    L += [on % 'function'] + ['#include <%s>' % c for c in BASE + ['buster/linker/%s.c' % m for m in modules if m != 'inflate']]
    L += (['#include <tests/linker/link_program.c>'] if modules else []) + [off] + ['#include <buster/tools/dev/%s_benchmark.c>' % unit]
    with open('%s/unity-%s.c' % (out, unit), 'w') as s:
        s.write('\n'.join(L) + '\n')
    add += ['build %s/unity-%s.o: one %s/unity-%s.c' % (out, unit, out, unit)]
    objects.append('%s/unity-%s.o' % (out, unit))
rule = ['rule one', '  command = clang $flags -O3 -Wno-unused-function -Wno-undefined-internal -MMD -MF $out.d -c $in -o $out', '  depfile = $out.d', '  deps = gcc',
        'rule ld', '  command = clang -static -no-pie -Wno-unused-command-line-argument -Wl,--wrap=__register_frame_info,--wrap=__deregister_frame_info '
        '-Wl,-z,max-page-size=0x200000 --ld-path=%s -Wl,-O0 -Wl,-e,buster_ld_entry $in -Wl,--push-state,--as-needed -lm -Wl,--pop-state -ldl -o $out' % shutil.which('ld.lld')]
# buster-ld first: it is the longest.
first = ['build %s/unity-ld.o: one %s/unity-ld.c' % (out, out)] + add
i = text.index('build ')
text = text[:i] + '\n'.join(rule + first) + '\n' + text[i:]
text = re.sub(r'build \S+/stub\.o: .*\n(?:  .*\n)+', '', text)
text = text.replace('%s/stub.o' % out, ' '.join(objects))
text = text.replace('default ', 'build %s/buster-ld: ld %s/unity-ld.o\ndefault %s/buster-ld ' % (out, out, out))
open(out + '/build.ninja', 'w').write(text)
