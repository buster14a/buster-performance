# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Copyright (c) 2026 David Gonzalez Martin.
"""Generate separately compiled operations and the declarations for a common harness."""
from itertools import product
from pathlib import Path

TYPES = (
    "__int128", "unsigned __int128", "long", "unsigned long",
    "int", "unsigned", "signed char", "unsigned char",
)
OPS = ("add", "sub", "mul")
COMMON = "typedef unsigned __int128 U; typedef unsigned long W;\n"

body = []
declarations = []
checks = []
for i, (a, b, c, op) in enumerate(product(TYPES, TYPES, TYPES, OPS)):
    if not any("__int128" in name for name in (a, b, c)):
        continue
    signature = f"int op{i}(U x,U y,U *z)"
    declarations.append("extern " + signature + ";")
    body.append(
        f"{signature} {{ {c} v; int f=__builtin_{op}_overflow(({a})x,({b})y,&v); "
        "*z=(U)v; return f; }"
    )
    checks.append(f'{{op{i},"{a} {op} {b} to {c}"}},')

Path("build/diff.c").write_text(COMMON + "\n".join(body))
Path("build/harness.c").write_text(
    "#include <stdio.h>\n" + COMMON + "\n".join(declarations)
    + "\nstruct op {int (*f)(U,U,U*);const char* name;} ops[]={\n"
    + "".join(checks) + "\n};\n" + Path("harness.inc").read_text()
)
