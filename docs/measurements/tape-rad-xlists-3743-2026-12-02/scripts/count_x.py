import gdb
gdb.execute("set pagination off")
gdb.execute("set confirm off")
gdb.execute("break front_engine_plan")
gdb.execute("run")
gdb.execute("ignore 1 900")
gdb.execute("continue")
start_pc = int(gdb.parse_and_eval("$pc"))
gdb.execute("delete")
counts = []
funcs = {}
trace = []
for hit in range(6):
    n = 0
    while True:
        gdb.execute("stepi", to_string=True)
        n += 1
        pc = int(gdb.parse_and_eval("$pc"))
        if hit == 3:
            b = gdb.block_for_pc(pc)
            while b is not None and b.function is None:
                b = b.superblock
            name = b.function.name if b is not None and b.function is not None else '?'
            funcs[name] = funcs.get(name, 0) + 1
            sal = gdb.find_pc_line(pc)
            trace.append("%s:%d %s" % (sal.symtab.filename.split('/')[-1] if sal.symtab else '?', sal.line, gdb.execute("x/i $pc", to_string=True).strip().split(':', 1)[-1].strip()))
        if pc == start_pc or n > 100000:
            break
    counts.append(n)
print("COUNTS", counts)
for k, v in sorted(funcs.items(), key=lambda kv: -kv[1])[:40]:
    print("FUNC", k, v)
open("trace-x.txt", "w").write("\n".join(trace) + "\n")
gdb.execute("kill")
