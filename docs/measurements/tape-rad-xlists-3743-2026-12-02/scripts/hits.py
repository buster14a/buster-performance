import gdb
gdb.execute("set pagination off")
gdb.execute("set confirm off")
for f in ("front_engine_plan", "front_paste", "front_substitute", "front_engine"):
    b = gdb.Breakpoint(f)
    b.ignore_count = 100000000
gdb.execute("run")
for b in gdb.breakpoints():
    print("HITS", b.location, b.hit_count)
