#!/usr/bin/env python3
# analyze.py RESULTS_DIR: a table of every list's configurations in a directory of linkbench's .tsv files: the median,
# minimum and maximum wall time in ms, the medians of the user and system CPU time, the peak resident set in MB and the
# median as a ratio of the list's first buster configuration's (base or base_1t).
import collections, glob, os, statistics, sys

def main():
    directory = sys.argv[1]
    for path in sorted(glob.glob(os.path.join(directory, '*.tsv'))):
        rows = collections.OrderedDict()
        failures = collections.Counter()
        with open(path) as f:
            header = f.readline().rstrip('\n').split('\t')
            for line in f:
                p = dict(zip(header, line.rstrip('\n').split('\t')))
                if p['status'] != '0':
                    failures[p['name']] += 1
                rows.setdefault(p['name'], []).append(p)
        if not rows:
            continue
        base = next((n for n in rows if n.startswith('base')), None)
        base_median = statistics.median(float(r['wall_us']) for r in rows[base]) if base else None
        print('## ' + os.path.basename(path)[:-4])
        print()
        print('| Configuration | Links | Median ms | Min | Max | User ms | System ms | Peak RSS MB | Median / base | Failures |')
        print('| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |')
        for name, r in rows.items():
            wall = [float(x['wall_us']) / 1000 for x in r]
            digits = 3 if statistics.median(wall) < 10 else 2
            ratio = '%.3f' % (statistics.median(wall) * 1000 / base_median) if base_median else ''
            print('| %s | %d | %.*f | %.*f | %.*f | %.*f | %.*f | %.1f | %s | %d |' % (
                name, len(r), digits, statistics.median(wall), digits, min(wall), digits, max(wall),
                digits, statistics.median(float(x['user_us']) for x in r) / 1000,
                digits, statistics.median(float(x['sys_us']) for x in r) / 1000,
                statistics.median(float(x['maxrss_kb']) for x in r) / 1024, ratio, failures[name]))
        print()

main()
