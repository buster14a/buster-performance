import gdb
gdb.execute("set pagination off")
gdb.execute("set confirm off")
gdb.execute("break front_condition")
gdb.execute("run")
results = []
for skip in (300, 300, 300, 300):
    gdb.execute("ignore 1 %d" % skip)
    gdb.execute("continue")
    # the line being evaluated
    text = ''
    frame = gdb.selected_frame()
    sp = int(gdb.parse_and_eval("$sp"))
    funcs = {}
    n = 0
    while True:
        gdb.execute("stepi", to_string=True)
        n += 1
        f = gdb.selected_frame()
        b = gdb.block_for_pc(int(gdb.parse_and_eval("$pc")))
        while b is not None and b.function is None:
            b = b.superblock
        name = b.function.name if b is not None and b.function is not None else '?'
        funcs[name] = funcs.get(name, 0) + 1
        if int(gdb.parse_and_eval("$sp")) > sp and name != 'front_condition' or n > 200000:
            break
    results.append((n, text, sorted(funcs.items(), key=lambda kv: -kv[1])[:8]))
for n, text, funcs in results:
    print("IF", n, text)
    print("   ", funcs)
gdb.execute("kill")
