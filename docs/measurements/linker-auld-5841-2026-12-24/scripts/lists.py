#!/usr/bin/env python3
# lists.py DIR: one linkbench list per input and hold. Link lines are linker-matrix-5842b-2026-12-22's.
import glob, os, sys
T = sys.argv[1]; I = T + "/inputs"; O = "/dev/shm/auld-claude"
GCC = "/usr/bin/../lib64/gcc/x86_64-pc-linux-gnu/16"; LIB64 = GCC + "/../../../../lib64"
SEARCH = ["-L" + GCC, "-L" + LIB64, "-L/lib/../lib64", "-L/usr/lib64", "-L/lib", "-L/usr/lib"]
COMMON = ["--hash-style=gnu", "--build-id", "--eh-frame-hdr", "-m", "elf_x86_64"]
C = ["-lgcc", "--as-needed", "-lgcc_s", "--no-as-needed", "-lc", "-lgcc", "--as-needed", "-lgcc_s", "--no-as-needed"]
CXX = ["-lstdc++", "-lm", "-lgcc_s", "-lgcc", "-lc", "-lgcc_s", "-lgcc"]
def pie(i, o, l=C):
    return COMMON + ["-pie", "-dynamic-linker", "/lib64/ld-linux-x86-64.so.2", "-o", o, LIB64 + "/Scrt1.o", LIB64 + "/crti.o", GCC + "/crtbeginS.o"] + SEARCH + i + l + [GCC + "/crtendS.o", LIB64 + "/crtn.o"]
def nopie(i, o, l=C):
    return COMMON + ["-dynamic-linker", "/lib64/ld-linux-x86-64.so.2", "-o", o, LIB64 + "/crt1.o", LIB64 + "/crti.o", GCC + "/crtbegin.o"] + SEARCH + i + l + [GCC + "/crtend.o", LIB64 + "/crtn.o"]
def static(i, o):
    return COMMON + ["-static", "-o", o, LIB64 + "/crt1.o", LIB64 + "/crti.o", GCC + "/crtbeginT.o"] + SEARCH + i + ["--start-group", "-lgcc", "-lgcc_eh", "-lc", "--end-group", GCC + "/crtend.o", LIB64 + "/crtn.o"]
def objs(d): return sorted(glob.glob(I + "/" + d + "/*.o"))
INPUTS = {
    "hello_pie": lambda o: pie(objs("hello"), o), "hello_static": lambda o: static(objs("hello"), o),
    "sqlite_o": lambda o: pie(objs("sqlite_o"), o, ["-lm"] + C), "sqlite_g": lambda o: pie(objs("sqlite_g"), o, ["-lm"] + C),
    "synth_o": lambda o: pie(objs("synth_o"), o), "synth_g": lambda o: pie(objs("synth_g"), o),
    "synthcpp_o": lambda o: pie(objs("synthcpp_o"), o, CXX), "synthcpp_g": lambda o: pie(objs("synthcpp_g"), o, CXX),
    "auld_o": lambda o: nopie(objs("auld_o"), o, ["-lz", "-lzstd"] + CXX),
}
os.makedirs(T + "/lists", exist_ok=True)
for hold, (a, b) in ((1, "ab"), (2, "cd")):
    linkers = [("auld", "auld", [T + "/bin/auld"], ["--threads=1"]), ("auldnf", "auldnf", [T + "/bin/auld", "--no-fork"], ["--threads=1"]),
               ("buster", "buster", [T + "/bin/buster-" + a], ["--lanes", "1"]), ("buster_b", "buster", [T + "/bin/buster-" + b], ["--lanes", "1"]),
               ("wild", "wild", ["/usr/bin/wild"], ["--no-threads"]), ("mold", "mold", ["/usr/bin/mold"], ["--no-threads"]), ("lld", "lld", ["/usr/bin/ld.lld"], ["--threads=1"])]
    for name, make in INPUTS.items():
        with open("%s/lists/%s.h%d.list" % (T, name, hold), "w") as f:
            for mode, cpu in (("1t", "2"), ("mt", "all")):
                for label, out, command, one in linkers:
                    f.write("\t".join([label + "_" + mode, cpu, T] + command + (one if mode == "1t" else []) + make("%s/%s/%s.out" % (O, name, out))) + "\n")
