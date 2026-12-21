#!/usr/bin/env python3
"""Summary of one strace log of a compile (buster#5673): calls by name and purpose, bytes moved, call sites.
usage: strace_sum.py LOG [--sites]"""
import re, sys, collections

CALL = re.compile(r'^(\d+)\s+([a-z_0-9]+)\((.*)\)\s+=\s+(-?\d+|0x[0-9a-f]+|\?)(.*)$')
FRAME = re.compile(r'^ > .*\(([A-Za-z_0-9.]+)\+0x[0-9a-f]+\) \[0x([0-9a-f]+)\]')

def classify_open(args, ret):
    m = re.match(r'(AT_FDCWD|\d+), "([^"]*)"(?:\.\.\.)?, ([A-Z_|0-9]+)', args)
    path, flags = (m.group(2), m.group(3)) if m else ('?', '?')
    rel = m is not None and m.group(1) != 'AT_FDCWD'
    if 'O_DIRECTORY' in flags:
        kind = 'directory'
    elif 'O_CREAT' in flags or 'O_WRONLY' in flags or 'O_RDWR' in flags:
        kind = 'output'
    elif path.endswith('.c'):
        kind = 'source'
    else:
        kind = 'header'
    if ret < 0:
        kind += ' (failed)'
    return kind, path, rel

def main():
    log = sys.argv[1]
    want_sites = '--sites' in sys.argv
    calls = collections.Counter()
    purpose = collections.Counter()
    bytes_by = collections.Counter()
    sites = collections.Counter()
    fds = {}
    relative_opens = 0
    last = None
    anon_maps = []
    for line in open(log, errors='replace'):
        m = CALL.match(line)
        if m:
            name, args, ret_text = m.group(2), m.group(3), m.group(4)
            ret = int(ret_text, 16) if ret_text.startswith('0x') else (0 if ret_text == '?' else int(ret_text))
            calls[name] += 1
            last = name
            key = name
            if name in ('openat', 'open'):
                kind, path, rel = classify_open(args, ret)
                relative_opens += rel
                key = f'openat {kind}'
                if ret >= 0:
                    fds[ret] = kind
            elif name in ('read', 'pread64'):
                fd = int(args.split(',')[0])
                kind = fds.get(fd, 'fd?')
                key = f'read {kind}'
                bytes_by[key] += max(ret, 0)
            elif name in ('write', 'writev', 'pwrite64'):
                fd = int(args.split(',')[0])
                kind = fds.get(fd, 'stderr/stdout' if fd in (1, 2) else 'fd?')
                key = f'{name} {kind}'
                bytes_by[key] += max(ret, 0)
            elif name == 'close':
                fd = int(args.split(',')[0])
                key = f'close {fds.pop(fd, "fd?")}'
            elif name in ('fstat', 'newfstatat', 'statx', 'stat'):
                first = args.split(',')[0]
                key = f'{name} {fds.get(int(first), "fd?")}' if first.isdigit() else f'{name} path'
            elif name == 'getdents64':
                key = 'getdents64'
                bytes_by[key] += max(ret, 0)
            elif name == 'mmap':
                parts = [p.strip() for p in args.split(',')]
                length = int(parts[1])
                if 'MAP_ANONYMOUS' in parts[3]:
                    key = 'mmap anonymous' + (' (fixed)' if 'MAP_FIXED' in parts[3] else '')
                    anon_maps.append(length)
                else:
                    fd = int(parts[4])
                    key = f'mmap file {fds.get(fd, "fd?")}' + (' populate' if 'MAP_POPULATE' in parts[3] else '') + (' shared' if 'MAP_SHARED' in parts[3] else '')
                bytes_by[key] += length
            elif name == 'madvise':
                parts = [p.strip() for p in args.split(',')]
                key = f'madvise {parts[2]}'
                if 'POPULATE' in parts[2]:
                    bytes_by[key] += int(parts[1])
            elif name == 'munmap':
                bytes_by[key] += int(args.split(',')[1])
            purpose[key] += 1
            continue
        f = FRAME.match(line)
        if f and last is not None:
            sites[(last, f.group(1))] += 1
            last = None
    total = sum(calls.values())
    print(f'total\t{total}')
    for name, n in calls.most_common():
        print(f'call\t{name}\t{n}')
    for key, n in sorted(purpose.items(), key=lambda kv: -kv[1]):
        extra = f'\t{bytes_by[key]}' if key in bytes_by else '\t'
        print(f'purpose\t{key}\t{n}{extra}')
    print(f'relative_opens\t{relative_opens}')
    print(f'anon_mmap_bytes\t{sum(anon_maps)}\t{len(anon_maps)}')
    if want_sites:
        for (name, fn), n in sorted(sites.items(), key=lambda kv: -kv[1]):
            print(f'site\t{name}\t{fn}\t{n}')

main()
