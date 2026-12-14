import gdb
# Instructions of front_substitute calls (raddbg_main.c), each with the tokens it put in xbuf and whether its macro is
# function-like: from entry until it returns.
gdb.execute("set pagination off")
gdb.execute("set confirm off")
gdb.execute("break front_substitute")
gdb.execute("run")
results = []
for i in range(32):
    gdb.execute("ignore 1 %d" % 450)
    gdb.execute("continue")
    try:
        Ft = gdb.parse_and_eval("F")
        macro = gdb.parse_and_eval("macro")
        before = int(Ft["xbuf_count"])
        body = int(macro["body_count"])
        flags = int(macro["flags"])
    except gdb.error:
        Ft = None
        before = body = flags = -1
    sp = int(gdb.parse_and_eval("$sp"))
    n = 0
    while True:
        gdb.execute("stepi", to_string=True)
        n += 1
        if int(gdb.parse_and_eval("$sp")) > sp or n > 200000:
            break
    after = int(Ft["xbuf_count"]) if Ft is not None else -1
    results.append((n, body, after - before, flags))
for n, body, made, flags in results:
    print("SUB", n, "body", body, "made", made, "flags", flags)
gdb.execute("kill")
