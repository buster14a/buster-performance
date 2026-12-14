# rounds.py DIRECTORY...: f2round.sh's rounds, each variant's cycles a read at the six sizes (the median and the range
# over its rounds' "head" and "head again" runs), and main's two paths over every round given.
import glob, re, statistics, sys
names = ['libicudata.so.78.3', 'libunwind-setjmp.so.0.0.0', 'plugin_jbd2.so', 'libgcc_s.so.1', 'libc.so.6', 'libstdc++.so.6']
main = {'main exact': {}, 'main vector': {}}
print('| Variant | ' + ' | '.join(f'`{n}`' for n in names) + ' |')
print('| --- |' + ' ---: |' * len(names))
def cell(values):
    return f'{statistics.median(values):,.0f} ({min(values):,.0f}–{max(values):,.0f}, {len(values)})' if values else ''
for directory in sys.argv[1:]:
    head = {}
    for path in sorted(glob.glob(directory + '/round-*.txt')):
        section = None
        for line in open(path):
            m = re.match(r'== (.*)', line)
            if m:
                section = m.group(1).strip()
                continue
            m = re.match(r'(\S+) (read|exact|vector) (\d+) (\d+) ([\d.]+) ([\d.]+)$', line.strip())
            if m:
                name = m.group(1).split('/')[-1]
                if section in ('head', 'head again'):
                    head.setdefault(name, []).append(float(m.group(5)))
                elif section in main:
                    main[section].setdefault(name, []).append(float(m.group(5)))
    print(f'| {directory.rstrip("/").split("-")[-1]} | ' + ' | '.join(cell(head.get(n, [])) for n in names) + ' |')
for section in main:
    print(f'| {section} | ' + ' | '.join(cell(main[section].get(n, [])) for n in names) + ' |')
