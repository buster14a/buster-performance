"""Run inside the benchmark directory containing compiler-{base,head}, src, inputs, and lock.sh."""
import csv
import os
from pathlib import Path
import subprocess
import sys

root = Path.cwd()
sqlite = Path(os.environ["SQLITE_DIR"])
clang = Path(os.environ["CLANG"]).resolve()
out = root / "results"
out.mkdir(exist_ok=True)
os.environ["LC_ALL"] = "C"

def locked(command, timeout=90, **kwargs):
    return subprocess.run(["./lock.sh", "taskset", "-c", "2", "timeout", "-k", "5", str(timeout),
                           *map(str, command)], check=True, **kwargs)

def write_row(table, row):
    with (out / table).open("a") as stream:
        csv.writer(stream, delimiter="\t", lineterminator="\n").writerow(row)

def generate_registry(n, dest):
    with dest.open("w") as stream:
        print("extern void register_value(unsigned);", file=stream)
        for i in range(n):
            print(f"static void reg{i}(void);", file=stream)
        print("void register_all(void) {", file=stream)
        for i in range(n):
            print(f"    reg{i}();", file=stream)
        print("}", file=stream)
        for i in range(n):
            print(f"static void reg{i}(void) {{ register_value({i}u); }}", file=stream)

def compile_cost():
    table = "compile.tsv"
    (out / table).write_text("source\tarch\tpath\tround\tbuild\tcycles\tinstructions\telapsed_ns\n")
    locked([clang, "-O2", "clock-run.c", "-o", out / "clock-run"])
    for n in (6000, 24000, 48000):
        generate_registry(n, Path(f"inputs/register{n}.c"))
    if Path("inputs/register.c").is_file():
        assert Path("inputs/register6000.c").read_bytes() == Path("inputs/register.c").read_bytes()
    sqlite_flags = ["-DSQLITE_OMIT_LOAD_EXTENSION", "-DSQLITE_THREADSAFE=0", "-DSQLITE_ENABLE_MEMSYS5", "-DSQLITE_ENABLE_RTREE", f"-I{sqlite}"]
    lexer_flags = ["-std=gnu23", "-Isrc/src", "-DBUSTER_LEXER_VARIANT_NAME=tier1_lexer", '-DBUSTER_LEXER_VARIANT_SOURCE="c_lexer.c"']
    cases = [(f"registry-{n}", f"inputs/register{n}.c", [], "znver5", "", 9) for n in (6000, 24000, 48000)]
    for path in ("", "--scalar"):
        cases.extend([("sqlite3", sqlite/"sqlite3.c", sqlite_flags, arch, path, 9) for arch in ("znver5","x86-64")])
        cases.extend([("lexer", "src/src/buster/compiler/c_lexer_variant.c", lexer_flags, "znver5", path, 9),
                      ("array-suite", "inputs/kernels.c", [], "znver5", path, 9)])
    for name, source, flags, arch, path, rounds in cases:
        for i in range(rounds + 1):
            for variant in (("base", "head") if i % 2 == 0 else ("head", "base")):
                compiler = "./compiler-" + variant
                obj = str(out / f"{name}-{arch}-{path}-{variant}.o")
                metrics = out / "compile.perf"
                command = ["perf", "stat", "-x", ",", "-o", metrics, "-e", "cycles:u,instructions:u", "--", out/"clock-run", out/"compile.ns",
                           compiler, "--tier1", "--lanes", "1", "-O2", f"-march={arch}", *([path] if path else []), *flags, "-c", source, "-o", obj]
                locked(command, stdout=subprocess.DEVNULL)
                values = {row[2]: int(row[0]) for row in csv.reader(metrics.read_text().splitlines()) if len(row) >= 3}
                write_row(table, (name, arch, path or "default", i, variant, values["cycles:u"], values["instructions:u"], int((out/"compile.ns").read_text())))
        print(name, arch, path or "default", flush=True)

def build_runtimes():
    for arch in ("znver5", "x86-64"):
        locked([clang, "-O2", "-c", "inputs/harness.c", "-o", out / "harness.o"])
        for pad in (0, 16, 32, 48):
            assembly = out / f"pad{pad}.S"
            assembly.write_text(f'.text\n.p2align 4\n.skip {pad}, 0xcc\n.section .note.GNU-stack,"",@progbits\n')
            locked([clang, "-c", assembly, "-o", out / f"pad{pad}.o"])
        sources = [("base","kernels.c"), ("head","kernels.c"), ("clang","kernels.c")]
        if arch == "znver5":
            sources.extend((("hand-head","kernels_hand.c"), ("hand-clang","kernels_hand.c")))
        for variant, source in sources:
            obj = out / f"{arch}-{variant}.o"
            command = [clang] if "clang" in variant else ["./compiler-" + variant.removeprefix("hand-"), "--tier1", "--lanes", "1", "--tier1-report", "--tier1-strict"]
            with (out/f"{arch}-{variant}.report").open("w") as report:
                locked([*command, "-O2", "-march="+arch, "-c", "inputs/"+source, "-o", obj], stdout=report, stderr=report)
            for pad in (0, 16, 32, 48):
                locked([clang, out/"harness.o", out/f"pad{pad}.o", obj, "-o", out/f"{arch}-{variant}-{pad}", "-lm"])
        for switch in ("--tier1-passes=-vectorize", "--scalar"):
            obj = out / f"{arch}-{switch}.o"
            locked(["./compiler-head", "--tier1", "--tier1-strict", "--lanes", "1", "-O2", "-march="+arch, switch,
                    "-c", "inputs/kernels.c", "-o", obj])
            compare = "base" if switch.startswith("--tier1-passes") else "head"
            assert obj.read_bytes() == (out/f"{arch}-{compare}.o").read_bytes(), (arch,switch)
        print("built and compared objects", arch, flush=True)

if __name__ == "__main__":
    {"compile": compile_cost, "build": build_runtimes}[sys.argv[1]]()
