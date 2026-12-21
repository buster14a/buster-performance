#!/usr/bin/env python3
"""Page faults of one compile by the memory they hit and by who took them (buster#5673).
Inputs are from runs with address randomisation off, so they share addresses:
  PF     perf script -F addr,ip,sym of `perf record -e page-faults -c 1 -d -g`
  SMAPS  /proc/PID/smaps as the compile leaves
  STRACE strace -k of the same command (names each mapping by the function that mapped it)
usage: pf_sum.py PF SMAPS STRACE [SMAPS_THPOFF]"""
import re, sys, collections

def read_smaps(path):
    vmas = []
    cur = None
    for line in open(path):
        m = re.match(r'^([0-9a-f]+)-([0-9a-f]+) (\S+) \S+ \S+ \S+\s*(.*)$', line)
        if m:
            cur = {'lo': int(m.group(1), 16), 'hi': int(m.group(2), 16), 'perm': m.group(3), 'name': m.group(4).strip()}
            vmas.append(cur)
        elif cur is not None:
            k, _, v = line.partition(':')
            if k == 'VmFlags':
                cur['flags'] = v.split()
            elif v.strip().endswith('kB'):
                cur[k] = int(v.split()[0])
    return vmas

def read_maps_from_strace(path):
    """(lo, hi, site) of every mmap, later ones first so a fixed remap inside a reservation wins."""
    maps = []
    call = re.compile(r'^\d+\s+mmap\((0x[0-9a-f]+|NULL), (\d+), [^)]*\)\s+=\s+(0x[0-9a-f]+)')
    frame = re.compile(r'^ > .*\(([A-Za-z_0-9.]+)\+0x[0-9a-f]+\)')
    pending = None
    for line in open(path, errors='replace'):
        m = call.match(line)
        if m:
            pending = (int(m.group(3), 16), int(m.group(3), 16) + int(m.group(2)), 'file' if 'MAP_ANONYMOUS' not in line else 'anon')
            continue
        f = frame.match(line)
        if f and pending is not None:
            maps.append((pending[0], pending[1], f.group(1), pending[2]))
            pending = None
        elif not line.startswith(' >'):
            pending = None
    return maps[::-1]

def label(vma, maps, binary):
    name = vma['name']
    if name.endswith(binary):
        return 'binary ' + {'r--p': 'read-only data', 'r-xp': 'code', 'rw-p': 'data'}.get(vma['perm'], vma['perm'])
    if name in ('[heap]', '[stack]', '[vdso]', '[vvar]', '[vvar_vclock]'):
        return name if name != '[heap]' else 'binary bss ([heap])'
    for lo, hi, site, kind in maps:
        if vma['lo'] >= lo and vma['lo'] < hi:
            if name:
                return f'file mapped by {site}: ' + ('object' if name.endswith('.o') or '(deleted)' in name else 'source or header')
            return f'anonymous, mapped by {site} ({(hi - lo) >> 20} MiB reserved)'
    return name if name else 'anonymous (bss or unnamed)'

def main():
    pf, smaps, strace = sys.argv[1], sys.argv[2], sys.argv[3]
    vmas = read_smaps(smaps)
    maps = read_maps_from_strace(strace)
    binary = 'buster-wf-cc'
    touched = {}
    if len(sys.argv) > 4:
        for v in read_smaps(sys.argv[4]):
            touched[v['lo']] = v
    # faults
    blocks = open(pf).read().split('\n\n')
    by_region = collections.Counter()
    by_origin = collections.Counter()
    by_region_origin = collections.Counter()
    total = 0
    for b in blocks:
        lines = [l for l in b.split('\n') if l.strip()]
        if not lines:
            continue
        addr = int(lines[0].split()[0], 16)
        frames = []
        for l in lines[1:]:
            parts = l.split()
            frames.append((int(parts[0], 16), parts[1] if len(parts) > 1 else '?'))
        kernel = [s for a, s in frames if a >= 0xffff800000000000]
        user = [s for a, s in frames if a < 0xffff800000000000]
        if kernel:
            if 'load_elf_binary' in kernel or any('execve' in k for k in kernel):
                origin = 'kernel: execve'
            else:
                names = [k for k in kernel if k.startswith(('ksys_', '__x64_sys_', '__do_sys_', 'vm_mmap_pgoff'))]
                origin = 'kernel: ' + (names[-1] if names else kernel[-1]) + ' called by ' + (user[0] if user else '?')
        else:
            origin = 'user: ' + (user[0] if user else '?')
        region = 'unmapped at exit'
        for v in vmas:
            if v['lo'] <= addr < v['hi']:
                region = label(v, maps, binary)
                break
        total += 1
        by_region[region] += 1
        by_origin[origin] += 1
        by_region_origin[(region, origin)] += 1
    print(f'faults\t{total}')
    for r, n in by_region.most_common():
        print(f'region\t{n}\t{r}')
    for (r, o), n in by_region_origin.most_common(40):
        print(f'region_origin\t{n}\t{r}\t{o}')
    # memory as the compile leaves it
    agg = collections.OrderedDict()
    for v in vmas:
        l = label(v, maps, binary)
        a = agg.setdefault(l, collections.Counter())
        a['size'] += v.get('Size', 0)
        a['rss'] += v.get('Rss', 0)
        a['anon'] += v.get('Anonymous', 0)
        a['huge'] += v.get('AnonHugePages', 0)
        a['vmas'] += 1
        t = touched.get(v['lo'])
        if t is not None:
            a['touched'] += t.get('Rss', 0)
    print('memory\tvmas\tsize_kB\trss_kB\tanon_kB\tanon_huge_kB\ttouched_kB_thp_off\tlabel')
    tot = collections.Counter()
    for l, a in agg.items():
        if a['rss'] or a['touched']:
            print(f"memory\t{a['vmas']}\t{a['size']}\t{a['rss']}\t{a['anon']}\t{a['huge']}\t{a['touched']}\t{l}")
        tot.update(a)
    print(f"memory\t{tot['vmas']}\t{tot['size']}\t{tot['rss']}\t{tot['anon']}\t{tot['huge']}\t{tot['touched']}\tall")
    if touched:
        tt = sum(v.get('Rss', 0) for v in touched.values())
        ta = sum(v.get('Anonymous', 0) for v in touched.values())
        print(f'thpoff_total_rss_kB\t{tt}\tanonymous_kB\t{ta}')

main()
