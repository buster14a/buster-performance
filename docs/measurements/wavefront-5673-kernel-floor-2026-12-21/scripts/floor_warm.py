#!/usr/bin/env python3
"""Warm compile floors (buster#5673): what a compile costs in the kernel in one long-lived process today
(buster-wf --bench-warm), and what is left once nothing is released between compiles.
usage: floor_warm.py RES WARM.tsv PRICES.tsv COUNTS.tsv OUT.tsv CORPUS...   (prints Markdown)"""
import sys, re, csv
res, warm_p, prices_p, counts_p, out = sys.argv[1:6]
corpora = sys.argv[6:]
warm = {r['corpus']: r for r in csv.DictReader(open(warm_p), delimiter='\t')}
price = {r['operation']: r for r in csv.DictReader(open(prices_p), delimiter='\t')}
cnt = {}
rows = list(csv.reader(open(counts_p), delimiter='\t'))
for row in rows[1:]:
    cnt[row[0]] = dict(zip(rows[0][1:], map(float, row[1:])))
def k(op): return float(price[op]['kernel_cycles'])
def t(op): return float(price[op]['cycles'])
INOTIFY = t('read of an inotify descriptor with no events')
OPEN_READ = t('openat(dirfd) + fstat + read + close, small header')
PAGE_MAP = t('big file mapped with MAP_POPULATE, one byte a page, unmapped')
STAT = t('fstatat(dirfd, name)')
KEPT = {1024: t('existing tmpfs file, mapping kept: copy + utimensat, 1024'), 1048576: t('existing tmpfs file, mapping kept: copy + utimensat, 1048576')}
KEPT_K = k('existing tmpfs file, mapping kept: copy + utimensat, 1048576')
OVER = {1048576: t('existing tmpfs file: open + write over + close, 1048576 bytes'), 4194304: t('existing tmpfs file: open + write over + close, 4194304 bytes')}
KEPT4 = t('existing tmpfs file, mapping kept: copy + utimensat, 4194304')
COPY_RATIO = KEPT4 / OVER[4194304]      # a copy into a kept mapping against write() over the file, 4 MiB
REQ = 15500.0                           # one request and reply on a kept AF_UNIX socket (the warm census record, #5249)
CLIENT = 137000.0                       # a spawned nostdlib client a request (same record)
SRC = re.compile(r'^\d+\s+read\(\d+, .*, 65536\)\s+= (\d+)')
MAP = re.compile(r'^\d+\s+mmap\(0x[0-9a-f]+, (\d+), PROT_READ, MAP_PRIVATE\|MAP_FIXED, \d+, 0\)')
WR = re.compile(r'^\d+\s+write\(\d+, "\\177ELF.*, (\d+)\)\s+= (\d+)')
def last_compile(p):
    src = mapped = obj = 0
    for l in open(p, errors='replace'):
        m = SRC.match(l)
        if m: src, mapped = int(m.group(1)), 0
        m = MAP.match(l)
        if m: mapped = int(m.group(1))
        m = WR.match(l)
        if m: obj = int(m.group(2))
    return src, mapped, obj
cols = {}
for c in corpora:
    w = warm[c]
    src, mapped, obj = last_compile(f'{res}/{c}/warm_strace_3.txt')
    src_bytes = mapped if mapped else src
    today_k = float(w['core_kernel']) if w['core_kernel'] != 'nan' else float(w['task_kernel'])
    if c == 'hello':    # below the counters' resolution: priced from its 7 calls (17.8 K kernel instructions measured)
        today_k = 2 * 0 + t('openat(dirfd) + read + close, small header') + t('existing tmpfs file: open + write over + close, 1024 bytes') + t('fstat of an open file')
    user = float(w['core_user']) if w['core_user'] != 'nan' else float(w['task_user'])
    pages = (src_bytes + 4095) // 4096
    source_changed = OPEN_READ + (PAGE_MAP * pages if mapped else 0.0)
    out_kernel = STAT + KEPT_K
    # today's write, from the profile: the sampled cycles in write over the run's compiles
    write_today = float(w.get('write_today', 'nan')) if 'write_today' in w else float('nan')
    floor_src = INOTIFY + source_changed + out_kernel          # the unit's own source changed
    floor_hdr = INOTIFY + OPEN_READ + out_kernel               # one small header changed, the source did not
    cols[c] = dict(source_bytes=src_bytes, source_mapped=int(bool(mapped)), object_bytes=obj, calls=float(w['calls_all']), faults=float(w['task_faults']),
                   user_today=user, kernel_today=today_k, floor_source_changed=floor_src, floor_header_changed=floor_hdr,
                   header_validation_by_stat=STAT * (cnt[c]['header_opens'] + 1), headers=cnt[c]['header_opens'],
                   request=REQ, client=CLIENT)
keys = list(next(iter(cols.values())).keys())
with open(out, 'w') as f:
    f.write('corpus\t' + '\t'.join(keys) + '\n')
    for c in corpora: f.write(c + '\t' + '\t'.join(f'{cols[c][x]:.1f}' for x in keys) + '\n')
def line(title, fn): print(f'| {title} | ' + ' | '.join(fn(cols[c]) for c in corpora) + ' |')
print('| a warm compile | ' + ' | '.join(corpora) + ' |'); print('|---|' + '---:|' * len(corpora))
line('source bytes (m: mapped)', lambda d: f"{d['source_bytes']:,.0f}{' m' if d['source_mapped'] else ''}")
line('object bytes', lambda d: f"{d['object_bytes']:,.0f}")
line('system calls today', lambda d: f"{d['calls']:g}")
line('page faults today', lambda d: f"{d['faults']:.0f}")
line('user K cycles today', lambda d: f"{d['user_today'] / 1e3:,.0f}")
line('kernel K cycles today', lambda d: f"{d['kernel_today'] / 1e3:,.1f}")
line('kernel K cycles at the floor, the source changed', lambda d: f"{d['floor_source_changed'] / 1e3:,.1f}")
line('kernel K cycles at the floor, one small header changed', lambda d: f"{d['floor_header_changed'] / 1e3:,.1f}")
line('without inotify: fstatat of every file, K cycles more', lambda d: f"{d['header_validation_by_stat'] / 1e3:,.1f}")
line('as a server: one request and reply, K cycles more', lambda d: f"{d['request'] / 1e3:.1f}")
line('with a spawned client a request, K cycles more', lambda d: f"{d['client'] / 1e3:.0f}")
print()
print(f'copy into a kept mapping / write() over the file, 4 MiB: {COPY_RATIO:.2f}; inotify read {INOTIFY:.0f}; open+fstat+read+close {OPEN_READ:.0f}; file page mapped {PAGE_MAP:.0f}; fstatat {STAT:.0f}; kept mapping + utimensat, kernel {KEPT_K:.0f}')
