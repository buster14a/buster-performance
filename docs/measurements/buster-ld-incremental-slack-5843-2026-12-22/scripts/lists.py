#!/usr/bin/env python3
# Writes lists/INPUT.MODE.list, the rows bench-daemon.py and ab.sh read: #4610's command lines (linker-comparison's
# gen_lists.py) with this directory's inputs. usage: lists.py
import glob, os, subprocess
D = os.path.expanduser("~/buster-fast-bench/5843-claude"); I = D + "/inputs"
GCC = os.path.dirname(subprocess.check_output(["gcc", "-print-libgcc-file-name"], text=True).strip())
L = os.path.realpath(GCC + "/../../..")
SEARCH = ["-L" + GCC, "-L" + L, "-L/usr/lib"]
COMMON = ["--hash-style=gnu", "--build-id", "--eh-frame-hdr", "-m", "elf_x86_64"]
C = ["-lgcc", "--as-needed", "-lgcc_s", "--no-as-needed", "-lc", "-lgcc", "--as-needed", "-lgcc_s", "--no-as-needed"]
CXX = ["-lstdc++", "-lm", "-lgcc_s", "-lgcc", "-lc", "-lgcc_s", "-lgcc"]
def pie(o, inputs, libs=C):
    return COMMON + ["-pie", "-dynamic-linker", "/lib64/ld-linux-x86-64.so.2", "-o", o, L + "/Scrt1.o", L + "/crti.o", GCC + "/crtbeginS.o"] + SEARCH + inputs + libs + [GCC + "/crtendS.o", L + "/crtn.o"]
def static(o, inputs, libs=[]):
    return COMMON + ["-static", "-o", o, L + "/crt1.o", L + "/crti.o", GCC + "/crtbeginT.o"] + SEARCH + inputs + libs + ["--start-group", "-lgcc", "-lgcc_eh", "-lc", "--end-group", GCC + "/crtend.o", L + "/crtn.o"]
def of(d, names): return [f"{I}/{d}/{n}.o" for n in names]
S = [f"s{i}" for i in range(512)] + ["main"]; P = [f"u{i}" for i in range(128)] + ["main"]
RAD = ["-lfreetype", "-lX11", "-lXext", "-lXfixes", "-lXrandr", "-lGL", "-lEGL", "--start-group", I + "/raddebugger/build/blake3.a", "-latomic", "--end-group", "-lpthread", "-lm", "-lrt", "-ldl"] + C
SELF = sorted(glob.glob(I + "/buster_self/*.o"), key=os.path.getsize, reverse=True)
INPUTS = {
    "hello_pie": lambda o: pie(o, [I + "/hello/hello.o"]), "hello_static": lambda o: static(o, [I + "/hello/hello.o"]),
    "sqlite_o": lambda o: pie(o, of("sqlite_o", ["shell", "sqlite3"]), ["-lm"] + C), "sqlite_g": lambda o: pie(o, of("sqlite_g", ["shell", "sqlite3"]), ["-lm"] + C),
    "raddbg": lambda o: pie(o, [I + "/raddebugger/build/raddbg.o"], RAD),
    "synth_o": lambda o: pie(o, of("synth_o", S)), "synth_g": lambda o: pie(o, of("synth_g", S)),
    "buster_self": lambda o: static(o, SELF, ["--push-state", "--as-needed", "-lm", "--pop-state", "-ldl"]),
    "synthcpp_o": lambda o: pie(o, of("synthcpp_o", P), CXX), "synthcpp_g": lambda o: pie(o, of("synthcpp_g", P), CXX),
}
os.makedirs(D + "/lists", exist_ok=True)
for name, make in INPUTS.items():
    for mode in ("1t", "mt"):
        suf, pin, lanes = ("_1t", "2", ["--lanes", "1"]) if mode == "1t" else ("", "all", [])
        with open(f"{D}/lists/{name}.{mode}.list", "w") as f:
            f.write("\t".join([f"base{suf}", pin, D, D + "/bin/compiler-base", "link-foreign"] + lanes + make(f"/dev/shm/5843-claude/{name}.out")) + "\n")
            f.write("\t".join([f"buster_ld{suf}", pin, D, D + "/bin/buster-ld-head"] + lanes + make(f"/dev/shm/5843-claude/{name}.out")) + "\n")
        # The plain links' A/B: both arms write one path, which is there (warm); `copies` of each binary.
        with open(f"{D}/lists/ab.{name}.{mode}.list", "w") as f:
            for c in range(4):
                for arm in (("base", "head") if c % 2 == 0 else ("head", "base")):
                    f.write("\t".join([f"{arm}{c}", pin, D, f"{D}/bin/copies/buster-ld-{arm}-{c}"] + lanes + make(f"/dev/shm/5843-claude/ab.{name}.out")) + "\n")
print(len(SELF), "objects of buster's own")
