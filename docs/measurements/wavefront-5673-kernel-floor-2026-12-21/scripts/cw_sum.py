#!/usr/bin/env python3
"""Whole-core census of compiles run one after another (buster#5673): cycles a run by the reason the core spent them.
Each sample is 100,003 cycles of CPU 2; rows come from kbucket ALL.
usage: cw_sum.py BUCKETS.tsv RUNS [--top N] [--leaves CATEGORY]
Rows: cat <cycles/run> <share> <category>; work <cycles/run> <share> <class>; leaf <cycles/run> <category> <symbol>."""
import sys, re, collections
from bucket_sum import work_of

PERIOD = 100003
COMPILER = ('buster-wf-cc', 'buster-wf', 'exit0')
LAUNCH = ('spawnn2', 'spawnn', 'taskset', 'perf', 'perf-exec')

SYS_GROUP = {
    'openat': 'sys openat (open a file or directory)', 'open': 'sys openat (open a file or directory)',
    'newfstat': 'sys fstat', 'newfstatat': 'sys fstatat', 'statx': 'sys statx', 'fstatfs': 'sys fstatfs',
    'read': 'sys read', 'pread64': 'sys pread', 'write': 'sys write', 'writev': 'sys write', 'do_writev': 'sys write', 'close': 'sys close',
    'getdents64': 'sys getdents64 (read a directory)',
    'mmap': 'sys mmap', 'munmap': 'sys munmap', 'madvise': 'sys madvise', 'process_madvise': 'sys process_madvise', 'brk': 'sys brk', 'mprotect': 'sys mprotect',
    'execve': 'exec (the new image: map segments, stack, tear down the old)',
    'access': 'sys access/faccessat', 'faccessat': 'sys access/faccessat', 'faccessat2': 'sys access/faccessat',
    'ftruncate': 'sys ftruncate', 'utimensat': 'sys utimensat', 'unlink': 'sys unlink', 'unlinkat': 'sys unlink',
    'wait4': 'sys wait4', 'clone3': 'sys clone/vfork', 'clone': 'sys clone/vfork', 'vfork': 'sys clone/vfork',
    'mkdir': 'sys mkdir/chdir', 'chdir': 'sys mkdir/chdir',
}
FAULT = {
    'anon-huge': 'fault: anonymous 2 MiB page (allocate, zero, map)',
    'anon-4k': 'fault: anonymous 4 KiB page (allocate, zero, map)',
    'file-map': 'fault: file pages mapped (fault-around)',
    'file-other': 'fault: file page, other',
    'wp': 'fault: copy on write',
    'huge-wp': 'fault: copy on write (huge)',
    'shmem': 'fault: tmpfs page (allocate, zero, map)',
    'mm-other': 'fault: other memory-management work',
    '-': 'fault: entry, VMA lookup, return',
}

def category(comm, kind_row, bucket, kind):
    # A process that is exiting has lost its name in a whole-CPU profile: perf prints ":<pid>". In a spawn loop those are
    # the compiles (the launcher lives on), so they count as the compiler.
    who = 'compiler' if comm in COMPILER or comm.startswith(':') else 'launcher' if comm in LAUNCH else 'other'
    if kind_row == 'U':
        return {'compiler': 'user: the compiler', 'launcher': 'launcher: user'}.get(who, 'other tasks: user')
    if bucket == 'tool:perf':
        return 'tool: perf record (not part of a compile)'
    if bucket == 'idle':
        return 'idle loop'
    if bucket.startswith('work:'):
        return 'kernel worker: ' + bucket[5:]
    if bucket == 'irq:rcu-callbacks':
        return 'interrupt: deferred frees (RCU callbacks)'
    if bucket == 'irq':
        return 'interrupt: timer tick and others'
    if who == 'launcher':
        if bucket == 'sys:execve':
            return 'launcher: exec before the new image'
        return 'launcher: spawn, wait and its own start'
    if who == 'other':
        return 'other tasks: kernel (' + comm.split('/')[0] + ')'
    if bucket == 'fault':
        return FAULT.get(kind, 'fault: ' + kind)
    if bucket.startswith('exit:'):
        return {'exit:mm': 'exit: tear down the address space', 'exit:files': 'exit: close files', 'exit:other': 'exit: the rest'}[bucket]
    if bucket == 'sys-return-work':
        return 'sys: work on return to user (deferred close)'
    if bucket.startswith('sys:'):
        name = bucket[4:]
        base = SYS_GROUP.get(name, 'sys ' + name)
        if name in ('mmap', 'madvise', 'process_madvise') and kind != '-':
            base += ' [populate: ' + kind + ']'
        if name in ('read', 'pread64', 'write') and kind != '-':
            base += ' [faults in the buffer: ' + kind + ']'
        return base
    return 'other: ' + bucket

def load(path):
    cats = collections.Counter()
    work = collections.Counter()
    leaves = collections.Counter()
    users = collections.Counter()
    for line in open(path):
        p = line.rstrip('\n').split('\t')
        if len(p) != 6:
            continue
        comm, kr, bucket, kind, leaf, n = p[0], p[1], p[2], p[3], p[4], int(p[5])
        c = category(comm, kr, bucket, kind)
        cats[c] += n
        if kr == 'K':
            if not c.startswith('tool') and c != 'idle loop':
                work[work_of(leaf)] += n
            leaves[(c, leaf)] += n
        elif comm in COMPILER or comm.startswith(':'):
            users[bucket] += n
    return cats, work, leaves, users

def main():
    path, runs = sys.argv[1], float(sys.argv[2])
    top = int(sys.argv[sys.argv.index('--top') + 1]) if '--top' in sys.argv else 0
    cats, work, leaves, users = load(path)
    scale = PERIOD / runs
    counted = sum(n for c, n in cats.items() if not c.startswith('tool') and c != 'idle loop')
    kernel = sum(n for c, n in cats.items() if not c.startswith('tool') and c != 'idle loop' and not c.endswith('user') and c != 'user: the compiler')
    print(f'# runs {runs:.0f}; cycles a run: all {counted * scale:.0f}, kernel {kernel * scale:.0f}, user {(counted - kernel) * scale:.0f}; left out: perf {cats.get("tool: perf record (not part of a compile)", 0) * scale:.0f}, idle {cats.get("idle loop", 0) * scale:.0f}')
    for c, n in cats.most_common():
        print(f'cat\t{n * scale:.0f}\t{n / counted:.4f}\t{c}')
    for w, n in work.most_common():
        print(f'work\t{n * scale:.0f}\t{n / max(1, kernel):.4f}\t{w}')
    if top:
        for (c, leaf), n in leaves.most_common(top):
            print(f'leaf\t{n * scale:.0f}\t{c}\t{leaf}')
        for sym, n in users.most_common(25):
            print(f'user\t{n * scale:.0f}\t{sym}')
    if '--leaves' in sys.argv:
        want = sys.argv[sys.argv.index('--leaves') + 1]
        for (c, leaf), n in leaves.most_common():
            if want in c:
                print(f'leafof\t{n * scale:.0f}\t{c}\t{leaf}')

if __name__ == "__main__":
    main()
