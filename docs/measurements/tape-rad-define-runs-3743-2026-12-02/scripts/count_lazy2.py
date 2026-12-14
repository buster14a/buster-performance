import gdb
gdb.execute("set pagination off")
gdb.execute("set confirm off")
gdb.execute("break c_tape_front.c:6509")
gdb.execute("run")
gdb.execute("ignore 1 1500")
gdb.execute("continue")
start_pc = int(gdb.parse_and_eval("$pc"))
gdb.execute("delete")
counts = []
lines = {}
funcs = {}
trace = []
for hit in range(6):
    n = 0
    while True:
        gdb.execute("stepi", to_string=True)
        n += 1
        pc = int(gdb.parse_and_eval("$pc"))
        sal = gdb.find_pc_line(pc)
        key = (sal.symtab.filename.split('/')[-1] if sal.symtab else '?', sal.line)
        if hit == 3:
            lines[key] = lines.get(key, 0) + 1
            b = gdb.block_for_pc(pc)
            while b is not None and b.function is None:
                b = b.superblock
            name = b.function.name if b is not None and b.function is not None else '?'
            funcs[name] = funcs.get(name, 0) + 1
            trace.append("%s:%d %s" % (key[0], key[1], gdb.execute("x/i $pc", to_string=True).strip().split(':', 1)[-1].strip()))
        if pc == start_pc or n > 20000:
            break
    counts.append(n)
print("COUNTS", counts)
for k, v in sorted(funcs.items(), key=lambda kv: -kv[1]):
    print("FUNC", k, v)
for k, v in sorted(lines.items(), key=lambda kv: -kv[1])[:70]:
    print("LINE", k, v)
open("trace-dr1.txt", "w").write("\n".join(trace) + "\n")
gdb.execute("kill")
