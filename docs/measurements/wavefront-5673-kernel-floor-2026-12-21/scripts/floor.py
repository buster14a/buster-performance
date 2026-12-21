#!/usr/bin/env python3
"""Cold floors of a compile's kernel work (buster#5673), bottom-up: what the whole-core census measured for each item,
less the operations a design removes, plus the operations it adds at prices measured on the same host.
usage: floor.py COUNTS.tsv CENSUS_OW.tsv CENSUS_FRESH.tsv OUT.tsv   (prints Markdown). Values are cycles a compile."""
import sys, math, collections

# Kernel cycles of one operation on the 9700X, Linux 6.18.50 (medians of prices.tsv, kernel column).
P = dict(
    null_process=109187,   # spawn + exec + exit + wait of a static program that only exits (whole core, user included)
    huge=80000,            # 2 MiB anonymous page: fault, zero, map, when the corpus has none to measure
    anon4k_dense=1150,     # 4 KiB anonymous page in a dense run, recycled memory
    fault_user=500,        # user-counter cycles that go with one 4 KiB fault (528 against 35 when the page is mapped)
    fstat=435,             # the fstat between an openat and a read (3,223 - 2,789)
    open_only=1530,        # openat(dirfd, name) of a header, left open (2,033 with its close)
    open_read_close=2789,
    fstatat=857,           # fstatat(dirfd, name): validate a header without opening it
    statx_dir=364,         # statx of an open directory
    file_page_populate=372,
    file_page_pread=372,
    mmap=2235, madvise=432, close=500, small_call=300,
    out_new_calls=7300,    # a new tmpfs file's open(O_EXCL) and close, without its bytes (7,618 for 1 KiB)
    out_over_calls=2500,   # an existing file's open and close (2,919 with 1 KiB written)
)

def table(path):
    rows = [l.rstrip('\n').split('\t') for l in open(path)]
    return rows[0], rows[1:]

def load_counts(path):
    head, rows = table(path)
    return {r[0]: {k: (int(v) if v.lstrip('-').isdigit() else v) for k, v in zip(head, r)} for r in rows}

def load_census(path):
    head, rows = table(path)
    out = collections.defaultdict(dict)
    for r in rows:
        for c, v in zip(head[2:], r[2:]):
            out[c][r[1]] = float(v)
    return out

def cold(n, census, fresh, over=None):
    g = lambda row: census.get(row, 0.0)
    pages = lambda kB: kB / 4.0
    faults = max(1, n['faults'])
    huge_now = n['arena_huge_kB'] // 2048
    out_bytes = n['output_bytes_written'] + n['output_bytes_mapped']
    # The counts are of a compile that writes over its object. A unit whose object is mapped then makes a new object
    # one of two ways: the middle tier builds it in anonymous memory and writes it out (that buffer is touched too);
    # the unity tier maps the new file and populates it (no write at all: the new file's pages are the output's cost).
    mapped_new = fresh and n['output_bytes_mapped'] > 0 and g('write, writev') == 0.0
    buffer_kB = out_bytes / 1024.0 if fresh and n['output_bytes_mapped'] > 0 and not mapped_new else 0.0
    huge_now += math.ceil(buffer_kB / 2048)
    anon4k_faults = n['faults_arenas'] - huge_now + n['faults_bss_data'] + n['faults_stack']
    file_faults = n['faults_binary'] + n['faults_file_inputs']
    entry = g('fault: entry, VMA lookup, other')
    out_mapped = n['output_bytes_mapped'] > 0 and (not fresh or mapped_new)
    madvise_anon = min(g('madvise, process_madvise (with populate)'), over.get('madvise, process_madvise (with populate)', 0.0)) if mapped_new else g('madvise, process_madvise (with populate)')
    madvise_out = g('madvise, process_madvise (with populate)') - madvise_anon
    notes = {}
    # 1. the process
    process = g('launcher: spawn, wait, exec before the new image') + g('exec: the new image') + g('exit: the rest') + g('deferred frees (RCU), timer ticks, other tasks')
    # 2. the image and 4. mapped inputs share the file-fault rows by their pages
    image_pages, input_pages = pages(n['binary_mapped_kB']), pages(n['input_mapped_kB'])
    file_fault = g('fault: file pages mapped') + entry * file_faults / faults
    image = file_fault * image_pages / max(1.0, image_pages + input_pages)
    inputs_mapped = file_fault - image
    # 3. anonymous memory
    anon = g('fault: anonymous 2 MiB page') + g('fault: anonymous 4 KiB page') + g('fault: copy on write') + entry * (anon4k_faults + huge_now) / faults + madvise_anon + (0.0 if out_mapped else g('mmap (with populate)'))
    touched = n['anon_touched_kB'] + buffer_kB
    huge_floor = math.ceil(touched / 2048)
    p_huge = g('fault: anonymous 2 MiB page') / huge_now if huge_now else P['huge']
    by_huge = huge_floor * p_huge
    by_4k = pages(touched) * P['anon4k_dense']
    anon_floor = min(anon, min(by_huge, by_4k) + P['mmap'] + P['madvise'])
    faults_left = pages(touched) if by_4k < by_huge else huge_floor
    user_saved = max(0.0, anon4k_faults + huge_now - faults_left) * P['fault_user']
    notes['huge pages today'] = huge_now
    notes['4 KiB anonymous faults today'] = anon4k_faults
    notes['anonymous kB touched'] = touched
    notes['2 MiB pages at the floor'] = huge_floor if by_huge <= by_4k else 0
    notes['kernel cycles a 2 MiB page (in place)'] = p_huge
    # 5. inputs opened and read, include search, descriptors closed
    opened = g('openat') + g('read') + g('fstat, fstatat, statx, fstatfs') + g('getdents64') + g('access, faccessat') + g('close') + g('exit: close files')
    all_opens = n['header_opens'] + n['failed_opens'] + n['dir_opens'] + n['units'] + n['output_files']
    per_open = g('openat') / max(1, all_opens)
    f = min(2.5, max(1.0, per_open / P['open_only']))
    opened_a = opened - min(n['header_fstats'] * P['fstat'], g('fstat, fstatat, statx, fstatfs'))
    removed = (g('openat') * (n['header_opens'] + n['failed_opens'] + n['dir_opens']) / max(1, all_opens)
               + g('read') * n['header_opens'] / max(1, n['header_opens'] + n['units'])
               + g('fstat, fstatat, statx, fstatfs') * n['header_fstats'] / max(1, n['header_fstats'] + (n['output_files'] if n['units'] > 1 or not out_mapped else 1))
               + g('getdents64') + g('exit: close files') * (1.0 if n['header_closes'] < n['header_opens'] else 0.0)
               + (g('close') * n['header_closes'] / max(1, n['header_closes'] + 2 * n['units']) if n['header_closes'] else 0.0))
    added = n['header_opens'] * f * P['fstatat'] + n['dir_opens'] * P['statx_dir'] + (n['header_bytes_read'] / 4096.0) * P['file_page_populate'] + P['open_only'] + P['mmap'] + P['close']
    opened_b = min(opened_a, opened - removed + added)
    notes['openat cycles a call (in place)'] = per_open
    notes['in-place factor on path lookups'] = f
    # 6. output
    output = g('write, writev') + (g('mmap (with populate)') + g('fault: tmpfs page') if out_mapped else 0.0) + madvise_out
    # 7. exit: unmapping
    exit_mm = g('exit: tear down the address space')
    small_now = image_pages + input_pages + pages(n['output_mapped_kB']) + (n['arena_rss_kB'] - n['arena_huge_kB']) / 4.0 + pages(n['bss_stack_data_touched_kB'])
    per_page = exit_mm / max(1.0, small_now + huge_now * 20)
    small_floor = image_pages + input_pages + pages(n['output_mapped_kB']) + (pages(touched) if by_4k < by_huge else 0)
    exit_floor = min(exit_mm, per_page * (small_floor + (huge_floor if by_huge <= by_4k else 0) * 20))
    # 8. other calls
    other = g('other calls and entry stubs') + g('munmap, brk, mprotect')
    other_floor = max(0.0, other - n['libc_start_calls'] * P['small_call'])
    items = [
        ('process: launcher, exec, exit bookkeeping, deferred frees', process, process, process),
        ("the compiler's image: its pages mapped", image, image, image),
        ('anonymous memory: faults, zeroing, populate, mmap', anon, anon_floor, anon_floor),
        ('inputs mapped (files of 64 KiB and more)', inputs_mapped, inputs_mapped, inputs_mapped),
        ('files opened, read and closed; include search', opened, opened_a, opened_b),
        ('output: bytes written or mapped', output, output, output),
        ('exit: unmapping', exit_mm, exit_floor, exit_floor),
        ('other calls', other, other_floor, other_floor),
    ]
    bound = (P['null_process'] + image + (anon_floor - P['mmap'] - P['madvise']) + (n['bytes_read'] + n['bytes_file_mapped']) / 4096.0 * P['file_page_pread'] + n['units'] * P['open_read_close']
             + output + n['output_files'] * (P['out_new_calls'] if fresh else P['out_over_calls']) + exit_floor)
    return items, user_saved, bound, notes

def main():
    counts = load_counts(sys.argv[1])
    census = {False: load_census(sys.argv[2]), True: load_census(sys.argv[3])}
    corpora = [c for c in counts if c in census[False]]
    out = open(sys.argv[4], 'w')
    out.write('corpus\toutputs\trow\ttoday\tfloor_a\tfloor_b\n')
    summary = {}
    for fresh in (False, True):
        for c in corpora:
            if c not in census[fresh]:
                continue
            items, user_saved, bound, notes = cold(counts[c], census[fresh][c], fresh, census[False][c])
            ck = census[fresh][c]['kernel cycles (counted)']
            cu = census[fresh][c]['user cycles (counted)']
            mode = 'new' if fresh else 'over'
            for name, t, a, b in items:
                out.write(f'{c}\t{mode}\t{name}\t{t:.0f}\t{a:.0f}\t{b:.0f}\n')
            st, sa, sb = (sum(i[k] for i in items) for k in (1, 2, 3))
            ka, kb = ck - (st - sa), ck - (st - sb)
            out.write(f'{c}\t{mode}\tkernel: sum of the rows above\t{st:.0f}\t{sa:.0f}\t{sb:.0f}\n')
            out.write(f'{c}\t{mode}\tkernel: counted, and the floors (counted less the rows\' savings)\t{ck:.0f}\t{ka:.0f}\t{kb:.0f}\n')
            out.write(f'{c}\t{mode}\tuser: counted, and less the faults that go ({user_saved / 500:.0f} x 500)\t{cu:.0f}\t{cu - user_saved:.0f}\t{cu - user_saved:.0f}\n')
            out.write(f'{c}\t{mode}\tall cycles\t{cu + ck:.0f}\t{cu - user_saved + ka:.0f}\t{cu - user_saved + kb:.0f}\n')
            out.write(f'{c}\t{mode}\tkernel: bound (a null process, the image, zeroing, input and output bytes, unmapping)\t\t\t{min(bound, kb):.0f}\n')
            for k, v in notes.items():
                out.write(f'{c}\t{mode}\tnote: {k}\t{v:.0f}\t\t\n')
            summary[(c, fresh)] = (cu, ck, ka, kb, user_saved, min(bound, kb), items, notes)
    out.close()
    M = lambda v: f'{v / 1e6:.3f}'
    K = lambda v: f'{v / 1e3:.0f}' if abs(v) >= 9950 else f'{v / 1e3:.1f}'
    for fresh in (False, True):
        print(f"\n### Cold, {'new objects' if fresh else 'objects written over'}: M cycles a compile\n")
        print('| corpus | user today | kernel today | kernel floor A | kernel floor B | kernel bound | all today | all at A | all at B | A | B |')
        print('|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|')
        for c in corpora:
            if (c, fresh) not in summary:
                continue
            cu, ck, ka, kb, us, bd, _, _ = summary[(c, fresh)]
            print(f'| {c} | {M(cu)} | {M(ck)} | {M(ka)} | {M(kb)} | {M(bd)} | {M(cu + ck)} | {M(cu - us + ka)} | {M(cu - us + kb)} | -{100 * (ck - ka + us) / (cu + ck):.1f}% | -{100 * (ck - kb + us) / (cu + ck):.1f}% |')
    for fresh in (False, True):
        print(f"\n### Cold rows, {'new objects' if fresh else 'objects written over'}: kernel K cycles a compile, today → floor A → floor B\n")
        names = [i[0] for i in summary[(corpora[0], fresh)][6]]
        print('| row | ' + ' | '.join(corpora) + ' |')
        print('|---|' + '---|' * len(corpora))
        for j, name in enumerate(names):
            cells = []
            for c in corpora:
                _, t, a, b = summary[(c, fresh)][6][j]
                parts = [K(t)]
                for v in (a, b):
                    if K(v) != parts[-1]:
                        parts.append(K(v))
                cells.append(' → '.join(parts))
            print(f'| {name} | ' + ' | '.join(cells) + ' |')
        note_names = list(summary[(corpora[0], fresh)][7].keys())
        for nn in note_names:
            vals = [summary[(c, fresh)][7][nn] for c in corpora]
            print(f'| _{nn}_ | ' + ' | '.join(f'{v:.2f}' if nn.startswith('in-place') else f'{v:,.0f}' for v in vals) + ' |')

main()
