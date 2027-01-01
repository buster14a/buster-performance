#!/usr/bin/env python3
"""arms.py IN.i K: writes every input of the replay experiment into the current folder, which has names.txt and groups/ already.
With all.txt there, names.txt is a part of its functions: only that part is copied, and farall_0 and farall_1 copy all once, for the control."""
import os, sys

sys.dont_write_bytecode = True
from copies import make, scan

src = open(sys.argv[1]).read()
k = int(sys.argv[2])
scanned = scan(src)
every = len(scanned) + 1
names = set(open('names.txt').read().split())
part_only = names if os.path.exists('all.txt') else None


def arm(path, *rest, **more):
    make(src, scanned, path + '.c', *rest, **{'only': part_only, **more})


for j in range(k + 1):
    arm('near_%d' % j, k, j, 1, names)
for j in (0, 1):
    for g in (8, 64):
        arm('at%d_%d' % (g, j), 1, j, g, names)
    arm('far_%d' % j, 1, j, every, names)
    arm('emptyfar_%d' % j, 1, j, every, names, empty=True)
for j in (k - 1, k):
    arm('emptynear_%d' % j, k, j, 1, names, empty=True)
if part_only:
    for j in (0, 1):
        arm('farall_%d' % j, 1, j, every, set(open('all.txt').read().split()), only=None)
for line in open('groups/groups.tsv'):
    g = line.split()[0]
    part = set(open('groups/%s.txt' % g).read().split())
    arm('far_' + g, 1, 1, every, part)
    for j in (k - 1, k):
        arm('near_%s_%d' % (g, j), k, j, 1, part)
