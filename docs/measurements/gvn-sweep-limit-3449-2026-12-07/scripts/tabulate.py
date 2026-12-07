#!/usr/bin/env python3
# tabulate.py RECORD: the record's table from rounds/main (the gate on main: grouping by the sort every round, by the
# sort past the 64th round as main does, and by the table every round) and rounds/change (the change, timed three
# times a cell). A cell's time is the median over the processes of each process's median.
import collections
import glob
import statistics
import sys

def load(pattern):
    cells = collections.defaultdict(list)
    for path in sorted(glob.glob(pattern)):
        for line in open(path):
            part = line.split()
            if len(part) == 11 and part[1].isdigit():
                cells[(part[0], int(part[1]), int(part[2]))].append([int(text) for text in part[3:]])
    return cells

record = sys.argv[1]
main = load(record + "/rounds/main/round-*.txt")
change = load(record + "/rounds/change/round-*.txt")
print("| Fixture | Width | Links | Instructions | Rounds | Sort, ticks | Main, ticks | Table, ticks | Table / sort | Table / main | Change, ticks | Change / main | Fastest process, change / main |")
print("| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |")
for key in sorted(main):
    rows = main[key]
    sort = statistics.median(row[5] for row in rows)
    limit = statistics.median(row[6] for row in rows)
    table = statistics.median(row[7] for row in rows)
    each = [statistics.median(row[5:8]) for row in change[key]]
    head = statistics.median(each)
    fastest = min(each) / min(row[6] for row in rows)
    print("| %s | %d | %d | %d | %d | %d | %d | %d | %.3f | %.3f | %d | %.3f | %.3f |" % (key[0], key[1], key[2], rows[0][0], rows[0][1], sort, limit, table, table / sort, table / limit, head, head / limit, fastest))
