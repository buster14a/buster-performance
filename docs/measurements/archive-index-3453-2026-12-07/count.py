# count.py (gdb): the instructions of one import_archive_vector call on the archive of LENGTH bytes, by function.
import gdb, os
length = int(os.environ['COUNT_LENGTH'])
gdb.execute('set pagination off')
gdb.execute('set confirm off')
gdb.execute('set disable-randomization on')
gdb.execute('break *import_archive_vector if $rdx == %d' % length)
gdb.execute('run benchmark-import > /dev/null')
target = int(gdb.parse_and_eval('*(unsigned long*)$rsp'))
counts = {}
total = 0
while True:
    pc = int(gdb.parse_and_eval('$pc'))
    if pc == target:
        break
    counts[pc] = counts.get(pc, 0) + 1
    total += 1
    gdb.execute('stepi', to_string=True)
by = {}
for pc, n in counts.items():
    s = gdb.execute('info symbol 0x%x' % pc, to_string=True).split(' ')[0]
    by[s] = by.get(s, 0) + n
out = open(os.environ['COUNT_OUT'], 'w')
out.write('total %d\n' % total)
for s, n in sorted(by.items(), key=lambda x: -x[1]):
    out.write('%8d %s\n' % (n, s))
out.close()
gdb.execute('kill')
gdb.execute('quit')
