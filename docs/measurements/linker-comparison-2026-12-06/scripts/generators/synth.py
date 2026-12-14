#!/usr/bin/env python3
# Generates a synthetic C program for link benchmarks: FILES translation units of FUNCS functions each, with calls
# across files (PLT32), extern data (GOTPCRELX/PC32), function pointer tables (R_X86_64_64 -> RELATIVE in a PIE),
# string literals (mergeable .rodata.str1.1) and libc calls. main() runs f_0_0(argc - 1), which takes no branch for
# argc == 1, so the linked program can be run to check the link.
import random
import sys
import os

files = int(sys.argv[1])
funcs = int(sys.argv[2])
out = sys.argv[3]
rng = random.Random(12345)
os.makedirs(out, exist_ok=True)

def fname(f, i):
    return f"f_{f}_{i}"

def gname(f, i):
    return f"g_{f}_{i}"

GLOBALS = 8
for f in range(files):
    lines = ["#include <stdio.h>", "#include <string.h>"]
    body = []
    for i in range(funcs):
        callees = [(rng.randrange(files), rng.randrange(funcs)) for _ in range(3)]
        data = [(rng.randrange(files), rng.randrange(GLOBALS)) for _ in range(2)]
        for (cf, ci) in callees:
            if cf != f:
                lines.append(f"extern int {fname(cf, ci)}(int);")
            else:
                lines.append(f"int {fname(cf, ci)}(int);")
        for (df, di) in data:
            if df != f:
                lines.append(f"extern long {gname(df, di)};")
        (c0, c1, c2) = callees
        (d0, d1) = data
        k = rng.randrange(1, 1000)
        body.append(f"""int {fname(f, i)}(int x)
{{
    int acc = x;
    for (int i = 0; i < (x & 7); i++) acc = acc * {k} + i;
    if (acc & 1) acc += {fname(*c0)}(acc >> 1);
    if (acc & 2) acc ^= {fname(*c1)}(acc + 3);
    acc += (int){gname(*d0)};
    {gname(*d1)} += acc;
    if (acc == {k * 7 + 12345}) printf("{fname(f, i)} %d %s\\n", acc, "{rng.choice(['alpha', 'beta', 'gamma', 'delta'])}");
    if (acc & 4) acc += table_{f}[acc & 3](acc);
    if (acc & 8) {{ char buf[32]; memset(buf, acc, sizeof(buf)); acc += buf[x & 31]; }}
    return acc + ((acc & 16) ? {fname(*c2)}(acc) : 0);
}}
""")
    for g in range(GLOBALS):
        lines.append(f"long {gname(f, g)};")
    lines.append(f"static int (*table_{f}[4])(int);")
    lines.extend(body)
    lines.append(f"static int (*table_{f}[4])(int) = {{ {', '.join(fname(f, rng.randrange(funcs)) for _ in range(4))} }};")
    with open(os.path.join(out, f"s{f}.c"), "w") as handle:
        handle.write("\n".join(lines) + "\n")

with open(os.path.join(out, "main.c"), "w") as handle:
    handle.write("#include <stdio.h>\nint f_0_0(int);\nint main(int argc, char** argv)\n{\n    (void)argv;\n    printf(\"%d\\n\", f_0_0(argc - 1));\n    return 0;\n}\n")
