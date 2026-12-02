import gdb
gdb.execute("set pagination off")
gdb.execute("set confirm off")
gdb.execute("break c_tape_front.c:8506")
gdb.execute("run")
# skip the first 3000 hits (warm up, plans made)
gdb.execute("ignore 1 3000")
gdb.execute("continue")
bps = gdb.breakpoints()
start_pc = int(gdb.parse_and_eval("$pc"))
gdb.execute("delete")
counts = []
lines = {}
for hit in range(5):
    n = 0
    while True:
        gdb.execute("stepi", to_string=True)
        n += 1
        pc = int(gdb.parse_and_eval("$pc"))
        sal = gdb.find_pc_line(pc)
        key = (sal.symtab.filename.split('/')[-1] if sal.symtab else '?', sal.line)
        if hit == 2:
            lines[key] = lines.get(key, 0) + 1
        if pc == start_pc or n > 5000:
            break
    counts.append(n)
print("COUNTS", counts)
for k, v in sorted(lines.items(), key=lambda kv: -kv[1])[:60]:
    print("LINE", k, v)
gdb.execute("kill")
