import gdb
gdb.execute("set pagination off")
gdb.execute("set confirm off")
gdb.execute("break __memmove_avx512_unaligned_erms")
gdb.execute("run")
callers = {}
sizes = {}
n = 0
while n < 4000:
    try:
        frame = gdb.selected_frame().older()
        name = frame.name() if frame is not None else '?'
        if name is None or name in ('memcpy', 'memmove'):
            older = frame.older() if frame is not None else None
            name = (older.name() if older is not None else '?') or '?'
        size = int(gdb.parse_and_eval("$rdx"))
        callers[name] = callers.get(name, 0) + 1
        sizes[name] = sizes.get(name, 0) + size
        n += 1
        gdb.execute("continue", to_string=True)
    except gdb.error:
        break
print("HITS", n)
for k, v in sorted(callers.items(), key=lambda kv: -kv[1])[:25]:
    print("CALLER", k, v, "bytes", sizes[k])
gdb.execute("kill")
