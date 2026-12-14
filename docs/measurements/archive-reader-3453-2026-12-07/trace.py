# gdb -q -batch -x count.py --args COMPILER benchmark-import --reads 3 --archive FILE, with COUNT_AT=ADDRESS: the
# instructions of the third call of the function at ADDRESS, by the function they are in.
import gdb, os
address = os.environ['COUNT_AT']
gdb.execute('set pagination off')
gdb.execute('break *' + address)
gdb.execute('run', to_string=True)
gdb.execute('continue', to_string=True)
gdb.execute('continue', to_string=True)
start = int(gdb.parse_and_eval('$rsp'))
counts = {}
order = []
total = 0
while True:
    pc = int(gdb.parse_and_eval('$pc'))
    block = gdb.block_for_pc(pc)
    name = None
    while block is not None and name is None:
        name = block.function.name if block.function is not None else None
        block = block.superblock
    name = name or gdb.execute('info symbol 0x%x' % pc, to_string=True).split()[0]
    if name not in counts:
        order.append(name)
    counts[name] = counts.get(name, 0) + 1
    if name == os.environ.get('COUNT_SHOW'):
        print(gdb.execute('x/i $pc', to_string=True).rstrip())
    total += 1
    gdb.execute('stepi', to_string=True)
    if int(gdb.parse_and_eval('$rsp')) > start:
        break
print('total', total)
for name in order:
    print('%6d %s' % (counts[name], name))
