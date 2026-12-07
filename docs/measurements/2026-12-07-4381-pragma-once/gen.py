# Generates the repro units: once{N}/ and guard{N}/ (N in 1000, 4000, 16000), and few/. Run in an empty directory.
import os
for n in (1000, 4000, 16000):
    for mode in ("once", "guard"):
        d = f"{mode}{n}"
        os.makedirs(f"{d}/po", exist_ok=True)
        for i in range(n):
            body = f"#pragma once\nextern int q{i};\n" if mode == "once" else f"#ifndef Q{i}_H\n#define Q{i}_H\nextern int q{i};\n#endif\n"
            open(f"{d}/po/p{i}.h", "w").write(body)
        open(f"{d}/unit.c", "w").write("".join(f'#include "po/p{i}.h"\n' for i in range(n)))
os.makedirs("few/po", exist_ok=True)
for i in range(4):
    open(f"few/po/o{i}.h", "w").write(f"#pragma once\nextern int o{i};\n")
for i in range(2000):
    open(f"few/po/g{i}.h", "w").write(f"#ifndef G{i}_H\n#define G{i}_H\nextern int g{i};\n#endif\n")
lines = [f'#include "po/o{i}.h"\n' for i in range(4)] + [f'#include "po/g{i}.h"\n' for i in range(2000)] + [f'#include "po/o{i}.h"\n' for i in range(4)]
open("few/unit.c", "w").write("".join(lines))
