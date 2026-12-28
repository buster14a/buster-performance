#!/usr/bin/env python3
"""make_probe.py REPO OUT: a copy of REPO's src/ in OUT with the probe and its two small changes to the engine."""
import shutil, sys, os
repo, out = sys.argv[1:3]
shutil.rmtree(out, ignore_errors=True); shutil.copytree(os.path.join(repo, 'src'), os.path.join(out, 'src'), ignore=shutil.ignore_patterns('samples', 'tests'))
def edit(path, pairs):
    p = os.path.join(out, 'src/buster', path); s = open(p).read()
    for old, new, count in pairs:
        assert s.count(old) == count, (path, old, s.count(old)); s = s.replace(old, new)
    open(p, 'w').write(s)
# 1. the depfile writer's buffers, one for each thread
edit('compiler/cli.c', [('static char wf_cli_dep_big_buf[65536];', 'static _Thread_local char wf_cli_dep_big_buf[65536];', 1),
    ('static uint8_t wf_cli_dep_cwd_eexist;', 'static _Thread_local uint8_t wf_cli_dep_cwd_eexist;', 1),
    ('static uint8_t wf_cli_dep_dir_eexist[8];', 'static _Thread_local uint8_t wf_cli_dep_dir_eexist[8];', 1),
    ('static int wf_cli_dep_dir_fd_seen[8];', 'static _Thread_local int wf_cli_dep_dir_fd_seen[8];', 1),
    ('static WfCliDepSet wf_cli_dep_set;', 'static _Thread_local WfCliDepSet wf_cli_dep_set;', 1)])
# 2. from which size a source is mapped instead of read
edit('compiler/unit.c', [('if (sz >= 65536u && (pre_got < sz || pre_buf != eng->src_arena))', 'if (sz >= wf_probe_map_limit && (pre_got < sz || pre_buf != eng->src_arena))', 1)])
edit('app/cc.c', [('#include <buster/compiler/unit.c>', '#include <stdint.h>\nstatic uint32_t wf_probe_map_limit = 65536u;\n#include <buster/compiler/unit.c>', 1),
    ('static int wf_cc_main(int argc, char** argv)\n{\n', 'static int wf_probe_main(int argc, char** argv);\nstatic int wf_cc_main(int argc, char** argv)\n{\n    if (argc > 2 && strcmp(argv[1], "--probe") == 0)\n    {\n        return wf_probe_main(argc, argv);\n    }\n', 1)])
# 3. the engine's memory calls go through the probe, which can keep an engine's memory for the next one
MEMORY = {'mmap(address, length, protection, flags, fd, offset)': 'void* pb_hook_mmap(void* addr, size_t n, int prot, int flags, int fd, off_t off);',
    'munmap(address, length)': 'int pb_hook_munmap(void* addr, size_t n);', 'madvise(address, length, advice)': 'int pb_hook_madvise(void* addr, size_t n, int advice);'}
edit('os.h', [(f'#define {call} wf_sys_{call}\n', f'{declared}\n#define {call} pb_hook_{call}\n', 1) for call, declared in MEMORY.items()])
shutil.copy(os.path.join(os.path.dirname(os.path.abspath(__file__)), 'probe.c'), os.path.join(out, 'src/buster/app/probe.c'))
with open(os.path.join(out, 'src/buster/app/cc.c'), 'a') as f: f.write('\n#include "probe.c"\n')
