import gdb
gdb.execute("set pagination off")
gdb.execute("set confirm off")
gdb.execute("break c_tape_front.c:8506")
gdb.execute("run")
gdb.execute("ignore 1 3000")
gdb.execute("continue")
start_pc = int(gdb.parse_and_eval("$pc"))
gdb.execute("delete")
n = 0
while True:
    pc = int(gdb.parse_and_eval("$pc"))
    sal = gdb.find_pc_line(pc)
    insn = gdb.execute("x/i $pc", to_string=True).strip().split(':', 1)[-1].strip()
    print("T %4d %5s %s" % (n, sal.line, insn[:90]))
    gdb.execute("stepi", to_string=True)
    n += 1
    if int(gdb.parse_and_eval("$pc")) == start_pc or n > 600:
        break
gdb.execute("kill")
