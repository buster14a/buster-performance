import gdb
gdb.execute("set pagination off")
gdb.execute("set confirm off")
for f in ("front_condition", "front_line_expand", "front_skip", "front_lex_line", "front_include"):
    try:
        b = gdb.Breakpoint(f)
        b.ignore_count = 100000000
    except Exception as e:
        print("NOBP", f, e)
gdb.execute("run")
for b in gdb.breakpoints():
    print("HITS", b.location, b.hit_count)
