#!/usr/bin/env python3
"""Counts of one compile that the floors are computed from (buster#5673), one row a corpus.
usage: counts.py RES_DIR CORPUS...   (reads CORPUS/aslr_strace_k.txt, aslr_pf.txt, aslr_smaps.txt, aslr_smaps_thpoff.txt, smoke.txt)"""
import sys, os, subprocess, collections
HERE = os.path.dirname(os.path.abspath(__file__))

def run(script, *args):
    return subprocess.run([sys.executable, os.path.join(HERE, script), *args], capture_output=True, text=True, check=True).stdout.splitlines()

def counts(res, c):
    d = os.path.join(res, c)
    o = collections.OrderedDict(corpus=c)
    purpose = {}
    nbytes = {}
    total = 0
    for line in run('strace_sum.py', f'{d}/aslr_strace_k.txt'):
        p = line.split('\t')
        if p[0] == 'total':
            total = int(p[1])
        elif p[0] == 'purpose':
            purpose[p[1]] = int(p[2])
            nbytes[p[1]] = int(p[3]) if len(p) > 3 and p[3] else 0
    g = lambda k: purpose.get(k, 0)
    b = lambda k: nbytes.get(k, 0)
    o['syscalls'] = total
    o['units'] = max(1, g('openat source') - g('mmap file header') * 0) if c in ('lua', 'musl') else 1
    if c in ('lua', 'musl'):
        o['units'] = g('openat output')
    o['header_opens'] = g('openat header') + (g('openat source') - o['units'] if c not in ('lua', 'musl') else g('openat source') - o['units'])
    o['header_fstats'] = g('fstat header') + max(0, g('fstat source') - (1 if c not in ('lua', 'musl') else 0))
    o['header_closes'] = g('close header')
    o['failed_opens'] = g('openat header (failed)') + g('openat source (failed)') + g('openat directory (failed)')
    o['dir_opens'] = g('openat directory')
    o['getdents_calls'] = g('getdents64')
    o['getdents_bytes'] = b('getdents64')
    o['access_calls'] = g('access') + g('faccessat')
    o['bytes_read'] = b('read header') + b('read source')
    o['header_bytes_read'] = b('read header') + (b('read source') if c not in ('lua', 'musl') else 0)
    o['bytes_file_mapped'] = b('mmap file source') + b('mmap file header')
    o['output_files'] = g('openat output')
    o['output_bytes_written'] = b('write output') + b('writev output')
    o['output_bytes_mapped'] = b('mmap file output populate shared')
    o['anon_mmaps'] = g('mmap anonymous') + g('mmap anonymous (fixed)')
    o['madvise_calls'] = sum(v for k, v in purpose.items() if k.startswith('madvise') or k.startswith('process_madvise'))
    o['libc_start_calls'] = sum(g(k) for k in ('brk', 'getrandom', 'arch_prctl', 'set_tid_address', 'set_robust_list', 'rseq', 'readlinkat', 'mprotect', 'prlimit64'))
    mem = {}
    faults = 0
    region = collections.Counter()
    for line in run('pf_sum.py', f'{d}/aslr_pf.txt', f'{d}/aslr_smaps.txt', f'{d}/aslr_strace_k.txt', f'{d}/aslr_smaps_thpoff.txt'):
        p = line.split('\t')
        if p[0] == 'faults':
            faults = int(p[1])
        elif p[0] == 'region':
            region[p[2]] += int(p[1])
        elif p[0] == 'memory' and p[1] != 'vmas':
            mem[p[7]] = [int(x) for x in p[1:7]]
    o['faults'] = faults
    cls = lambda pred: sum(n for k, n in region.items() if pred(k))
    o['faults_file_inputs'] = cls(lambda k: k.startswith('file mapped by wf_read_source') or k.startswith('file mapped by wf_pp_push'))
    o['faults_binary'] = cls(lambda k: k.startswith('binary code') or k.startswith('binary read-only'))
    o['faults_bss_data'] = cls(lambda k: k.startswith('anonymous (bss') or k.startswith('binary data') or k.startswith('binary bss'))
    o['faults_stack'] = cls(lambda k: k == '[stack]')
    o['faults_arenas'] = cls(lambda k: k.startswith('anonymous, mapped'))
    o['faults_output_map'] = cls(lambda k: 'object' in k)
    o['faults_other'] = faults - sum(o[k] for k in ('faults_file_inputs', 'faults_binary', 'faults_bss_data', 'faults_stack', 'faults_arenas', 'faults_output_map'))
    col = lambda pred, i: sum(v[i] for k, v in mem.items() if pred(k) and k != 'all')
    anon = lambda k: k.startswith('anonymous, mapped')
    o['reserved_kB'] = mem['all'][1]
    o['rss_kB'] = mem['all'][2]
    o['arena_rss_kB'] = col(anon, 2)
    o['arena_huge_kB'] = col(anon, 4)
    o['arena_touched_kB'] = col(anon, 5)
    o['bss_stack_data_touched_kB'] = col(lambda k: k.startswith('anonymous (bss') or k.startswith('binary data') or k.startswith('binary bss') or k == '[stack]', 5)
    o['binary_mapped_kB'] = col(lambda k: k.startswith('binary code') or k.startswith('binary read-only'), 2)
    o['input_mapped_kB'] = col(lambda k: k.startswith('file mapped by wf_read_source') or k.startswith('file mapped by wf_pp_push'), 2)
    o['output_mapped_kB'] = col(lambda k: 'object' in k, 2)
    o['anon_touched_kB'] = sum(v[5] for k, v in mem.items() if k != 'all' and (anon(k) or k.startswith('anonymous (bss') or k.startswith('binary data') or k.startswith('binary bss') or k == '[stack]'))
    smoke = open(f'{d}/smoke.txt').read().split()
    o['object_bytes_or_count'] = int(smoke[2].split('=')[1])
    return o

def main():
    res = sys.argv[1]
    rows = [counts(res, c) for c in sys.argv[2:]]
    keys = list(rows[0].keys())
    print('\t'.join(keys))
    for r in rows:
        print('\t'.join(str(r[k]) for k in keys))

main()
