#!/usr/bin/env python3
# lists5842.py TASK_DIR LINK_COMMAND_FILE: writes one linkbench list per input and hold (lists/INPUT.hN.list).
# Link lines are linker-comparison-2026-12-06/scripts/gen_lists.py's. Each list holds three modes of every linker:
#   NAME_1t  one thread, on CPU 2        NAME_1u  one thread, on any CPU        NAME_mt  default threads, any CPU
# NAME: bald wild mold lld; main and p4871 (default options), main_b and p4871_b (a second fresh copy of the same
# executable, the A/A control), main_eq and p4871_eq (--merge-strings --dedup-unwind). Each NAME has its own output
# path (mklists.py's --own), which its three modes and a build's second copy share: they write the same number of bytes.
import os, sys
T, command_file = sys.argv[1:3]
I = T + "/inputs"
O = "/dev/shm/5842-claude"
SELF = T + "/trees/self/build/cmake/native"
BALD = T + "/bin/bald"
GCC = "/usr/bin/../lib64/gcc/x86_64-pc-linux-gnu/16"
LIB64 = GCC + "/../../../../lib64"
SEARCH = ["-L" + GCC, "-L" + LIB64, "-L/lib/../lib64", "-L/usr/lib64", "-L/lib", "-L/usr/lib"]
COMMON = ["--hash-style=gnu", "--build-id", "--eh-frame-hdr", "-m", "elf_x86_64"]
C_LIBS = ["-lgcc", "--as-needed", "-lgcc_s", "--no-as-needed", "-lc", "-lgcc", "--as-needed", "-lgcc_s", "--no-as-needed"]
CXX_LIBS = ["-lstdc++", "-lm", "-lgcc_s", "-lgcc", "-lc", "-lgcc_s", "-lgcc"]
RAD_LIBS = ["-lfreetype", "-lX11", "-lXext", "-lXfixes", "-lXrandr", "-lGL", "-lEGL", "--start-group",
            I + "/raddebugger/build/blake3.a", "-latomic", "--end-group", "-lpthread", "-lm", "-lrt", "-ldl"] + C_LIBS

def pie(inputs, out, libs=C_LIBS):
    return (COMMON + ["-pie", "-dynamic-linker", "/lib64/ld-linux-x86-64.so.2", "-o", out,
                      LIB64 + "/Scrt1.o", LIB64 + "/crti.o", GCC + "/crtbeginS.o"] + SEARCH + inputs + libs +
            [GCC + "/crtendS.o", LIB64 + "/crtn.o"])

def static(inputs, out, libs=[]):
    return (COMMON + ["-static", "-o", out, LIB64 + "/crt1.o", LIB64 + "/crti.o", GCC + "/crtbeginT.o"] + SEARCH +
            inputs + libs + ["--start-group", "-lgcc", "-lgcc_eh", "-lc", "--end-group", GCC + "/crtend.o", LIB64 + "/crtn.o"])

def objects(directory, names):
    return [I + "/" + directory + "/" + name for name in names]

SYNTH = ["s%d.o" % i for i in range(512)] + ["main.o"]
SYNTHCPP = ["u%d.o" % i for i in range(128)] + ["main.o"]
SQLITE = ["shell.o", "sqlite3.o"]
SELF_OBJECTS = [SELF + "/" + w for w in open(command_file).read().split() if w.endswith(".o")]
SELF_LIBS = ["--push-state", "--as-needed", "-lm", "--pop-state", "-ldl"]
INPUTS = {
    "hello_pie": lambda out: pie([I + "/hello/hello.o"], out),
    "hello_static": lambda out: static([I + "/hello/hello.o"], out),
    "sqlite_o": lambda out: pie(objects("sqlite_o", SQLITE), out, ["-lm"] + C_LIBS),
    "sqlite_g": lambda out: pie(objects("sqlite_g", SQLITE), out, ["-lm"] + C_LIBS),
    "raddbg": lambda out: pie([I + "/raddebugger/build/raddbg.o"], out, RAD_LIBS),
    "synth_o": lambda out: pie(objects("synth_o", SYNTH), out),
    "synth_g": lambda out: pie(objects("synth_g", SYNTH), out),
    "buster_self": lambda out: static(SELF_OBJECTS, out, SELF_LIBS),
    "synthcpp_o": lambda out: pie(objects("synthcpp_o", SYNTHCPP), out, CXX_LIBS),
    "synthcpp_g": lambda out: pie(objects("synthcpp_g", SYNTHCPP), out, CXX_LIBS),
}
EQUAL = ["--merge-strings", "--dedup-unwind"]
for hold, copies in ((1, "ab"), (2, "cd")):
    def buster(build, copy):
        return [T + "/bin/" + build + "-" + copies[copy]]
    # name, output's name, command, one-thread options
    linkers = [("bald", "bald", [BALD, "--no-incremental", "--cache=0"], ["--threads=1"]),
               ("wild", "wild", ["/usr/bin/wild"], ["--no-threads"]),
               ("mold", "mold", ["/usr/bin/mold"], ["--no-threads"]),
               ("lld", "lld", ["/usr/bin/ld.lld"], ["--threads=1"])]
    for build in ("p4871", "main"):
        linkers += [(build, build, buster(build, 0), ["--lanes", "1"]),
                    (build + "_b", build, buster(build, 1), ["--lanes", "1"]),
                    (build + "_eq", build + "_eq", buster(build, 0) + EQUAL, ["--lanes", "1"])]
    for name, make in INPUTS.items():
        with open("%s/lists/%s.h%d.list" % (T, name, hold), "w") as file:
            for mode, cpu in (("1t", "2"), ("1u", "all"), ("mt", "all")):
                for label, output, command, one in linkers:
                    arguments = command + (one if mode != "mt" else []) + make("%s/%s/%s.out" % (O, name, output))
                    file.write("\t".join([label + "_" + mode, cpu, T] + arguments) + "\n")
