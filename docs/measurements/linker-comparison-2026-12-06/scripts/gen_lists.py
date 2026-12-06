#!/usr/bin/env python3
# Writes linkbench lists for the linker comparison: one list per input and thread mode, each linker given the clang
# driver's own ld command line (clang -### on benchpress), its output on tmpfs under /dev/shm/linkers-claude.
# usage: gen_lists.py OUTDIR BUSTER_LINK_COMMAND_FILE
import os
import sys

D = "/home/david/buster-fast-bench/linkers-claude"
I = D + "/inputs"
O = "/dev/shm/linkers-claude"
BUSTER_BUILD = D + "/tree/build/cmake/native"
COMPILER = D + "/tree/build/compiler"
BALD = D + "/bin/bald"
RADLINK = D + "/bin/radlink"
GCC = "/usr/bin/../lib64/gcc/x86_64-pc-linux-gnu/16"
LIB64 = GCC + "/../../../../lib64"
SEARCH = ["-L" + GCC, "-L" + LIB64, "-L/lib/../lib64", "-L/usr/lib64", "-L/lib", "-L/usr/lib"]
COMMON = ["--hash-style=gnu", "--build-id", "--eh-frame-hdr", "-m", "elf_x86_64"]
C_LIBS = ["-lgcc", "--as-needed", "-lgcc_s", "--no-as-needed", "-lc", "-lgcc", "--as-needed", "-lgcc_s", "--no-as-needed"]
CXX_LIBS = ["-lstdc++", "-lm", "-lgcc_s", "-lgcc", "-lc", "-lgcc_s", "-lgcc"]


def pie(inputs, out, libs=C_LIBS):
    return (COMMON + ["-pie", "-dynamic-linker", "/lib64/ld-linux-x86-64.so.2", "-o", out,
                      LIB64 + "/Scrt1.o", LIB64 + "/crti.o", GCC + "/crtbeginS.o"] + SEARCH + inputs + libs +
            [GCC + "/crtendS.o", LIB64 + "/crtn.o"])


def static(inputs, out, before=[], libs=[]):
    return (COMMON + ["-static"] + before + ["-o", out, LIB64 + "/crt1.o", LIB64 + "/crti.o", GCC + "/crtbeginT.o"] +
            SEARCH + inputs + libs + ["--start-group", "-lgcc", "-lgcc_eh", "-lc", "--end-group", GCC + "/crtend.o",
                                      LIB64 + "/crtn.o"])


def objects(directory, names):
    return [I + "/" + directory + "/" + name for name in names]


SYNTH = ["s%d.o" % i for i in range(512)] + ["main.o"]
SYNTHCPP = ["u%d.o" % i for i in range(128)] + ["main.o"]


def swap(names, old, new):
    return [new if name == old else name for name in names]


def buster_self(out):
    words = open(sys.argv[2]).read().split()
    inputs = [BUSTER_BUILD + "/" + w for w in words if w.endswith(".o")]
    libs = ["--push-state", "--as-needed", "-lm", "--pop-state", "-ldl"]
    # buster's own build also passes --wrap=__register_frame_info --wrap=__deregister_frame_info, which link-foreign
    # refuses; every linker links without them here, and the output still preprocesses (check.sh runs -E).
    return static(inputs, out, libs=libs)


RAD_LIBS = ["-lfreetype", "-lX11", "-lXext", "-lXfixes", "-lXrandr", "-lGL", "-lEGL", "--start-group",
            I + "/raddebugger/build/blake3.a", "-latomic", "--end-group", "-lpthread", "-lm", "-lrt", "-ldl"] + C_LIBS

# input name -> function of the output path giving the ld arguments
ELF_INPUTS = {
    "hello_pie": lambda out: pie([I + "/hello/hello.o"], out),
    "hello_static": lambda out: static([I + "/hello/hello.o"], out),
    "sqlite_o": lambda out: pie(objects("sqlite_o", ["shell.o", "sqlite3.o"]), out, ["-lm"] + C_LIBS),
    "sqlite_g": lambda out: pie(objects("sqlite_g", ["shell.o", "sqlite3.o"]), out, ["-lm"] + C_LIBS),
    "synth_o": lambda out: pie(objects("synth_o", SYNTH), out),
    "synth_g": lambda out: pie(objects("synth_g", SYNTH), out),
    "synth_static": lambda out: static(objects("synth_o", SYNTH), out),
    "synthcpp_o": lambda out: pie(objects("synthcpp_o", SYNTHCPP), out, CXX_LIBS),
    "synthcpp_g": lambda out: pie(objects("synthcpp_g", SYNTHCPP), out, CXX_LIBS),
    "buster_self": buster_self,
    "raddbg": lambda out: pie([I + "/raddebugger/build/raddbg.o"], out, RAD_LIBS),
    "edit_synth_g": lambda out: pie(objects("synth_g", swap(SYNTH, "s7.o", "s7{AB}.o")), out),
    "edit_synthcpp_g": lambda out: pie(objects("synthcpp_g", swap(SYNTHCPP, "u7.o", "u7{AB}.o")), out, CXX_LIBS),
}

# (name, cpu, linker prefix, mode): mode "mt" lists run with the linkers' own threads, "1t" lists on CPU 2.
ELF_LINKERS = [
    ("lld", "all", ["/usr/bin/ld.lld"], "mt"),
    ("mold", "all", ["/usr/bin/mold"], "mt"),
    ("wild", "all", ["/usr/bin/wild"], "mt"),
    ("bald", "all", [BALD, "--no-incremental", "--cache=0"], "mt"),
    ("bald_default", "all", [BALD], "mt"),
    ("gold_mt", "all", ["/usr/bin/ld.gold", "--threads"], "mt"),
    ("buster", "all", [COMPILER, "link-foreign"], "mt"),
    ("buster_l8", "all", [COMPILER, "link-foreign", "--lanes", "8"], "mt"),
    ("buster_eq", "all", [COMPILER, "link-foreign", "--merge-strings", "--dedup-unwind"], "mt"),
    ("bfd_1t", "2", ["/usr/bin/ld.bfd"], "1t"),
    ("gold_1t", "2", ["/usr/bin/ld.gold"], "1t"),
    ("lld_1t", "2", ["/usr/bin/ld.lld", "--threads=1"], "1t"),
    ("mold_1t", "2", ["/usr/bin/mold", "--no-threads"], "1t"),
    ("wild_1t", "2", ["/usr/bin/wild", "--no-threads"], "1t"),
    ("bald_1t", "2", [BALD, "--no-incremental", "--cache=0", "--threads=1"], "1t"),
    ("buster_1t", "2", [COMPILER, "link-foreign", "--lanes", "1"], "1t"),
    ("buster_eq_1t", "2", [COMPILER, "link-foreign", "--lanes", "1", "--merge-strings", "--dedup-unwind"], "1t"),
]

# Short lists for the inputs whose groups ran before the equal-work rows were added: buster by default and with the
# string merging and CIE pooling the other linkers do by default, against the fastest of them.
EQ_LINKERS = [
    ("buster", "all", [COMPILER, "link-foreign"], "eqmt"),
    ("buster_eq", "all", [COMPILER, "link-foreign", "--merge-strings", "--dedup-unwind"], "eqmt"),
    ("wild", "all", ["/usr/bin/wild"], "eqmt"),
    ("mold", "all", ["/usr/bin/mold"], "eqmt"),
    ("bald", "all", [BALD, "--no-incremental", "--cache=0"], "eqmt"),
    ("buster_1t", "2", [COMPILER, "link-foreign", "--lanes", "1"], "eq1t"),
    ("buster_eq_1t", "2", [COMPILER, "link-foreign", "--lanes", "1", "--merge-strings", "--dedup-unwind"], "eq1t"),
    ("wild_1t", "2", ["/usr/bin/wild", "--no-threads"], "eq1t"),
    ("mold_1t", "2", ["/usr/bin/mold", "--no-threads"], "eq1t"),
    ("bald_1t", "2", [BALD, "--no-incremental", "--cache=0", "--threads=1"], "eq1t"),
]

EDIT_LINKERS = [
    ("lld", "all", ["/usr/bin/ld.lld"], "mt"),
    ("mold", "all", ["/usr/bin/mold"], "mt"),
    ("wild", "all", ["/usr/bin/wild"], "mt"),
    ("bald", "all", [BALD, "--no-incremental", "--cache=0"], "mt"),
    ("bald_incremental", "all", [BALD], "mt"),
    ("buster", "all", [COMPILER, "link-foreign"], "mt"),
    ("bald_incremental_1t", "2", [BALD, "--threads=1"], "1t"),
    ("buster_1t", "2", [COMPILER, "link-foreign", "--lanes", "1"], "1t"),
    ("mold_1t", "2", ["/usr/bin/mold", "--no-threads"], "1t"),
    ("wild_1t", "2", ["/usr/bin/wild", "--no-threads"], "1t"),
]


def pe_args(directory, out, debug):
    names = ["s%d.obj" % i for i in range(512)] + ["main.obj", "crt_stub.obj"]
    # radlink needs the machine named (without it, its subsystem version lookup fails and the entry goes unresolved).
    args = ["/NOLOGO", "/OUT:" + out, "/ENTRY:mainCRTStartup", "/SUBSYSTEM:CONSOLE", "/NODEFAULTLIB", "/INCREMENTAL:NO",
            "/MACHINE:X64"]
    if debug:
        args += ["/DEBUG", "/PDB:" + out[:-4] + ".pdb"]
    # Relative to the list's working directory D: radlink reads an argument starting with '/' as an option, so an
    # absolute Unix path never reaches it as an input.
    return args + ["inputs/" + directory + "/" + name for name in names]


PE_LINKERS = [
    ("radlink", "all", [RADLINK], [], "mt"),
    ("lld_link", "all", ["/usr/bin/lld-link"], [], "mt"),
    ("bald", "all", [BALD, "--flavor", "lld-link"], [], "mt"),
    ("radlink_1t", "2", [RADLINK], ["/RAD_WORKERS:1"], "1t"),
    ("lld_link_1t", "2", ["/usr/bin/lld-link"], ["/threads:1"], "1t"),
    ("bald_1t", "2", [BALD, "--flavor", "lld-link"], ["/threads:1"], "1t"),
]


def line(name, cpu, argv):
    return "\t".join([name, cpu, D] + argv)


def main():
    outdir = sys.argv[1]
    os.makedirs(outdir, exist_ok=True)
    lists = {}
    for input_name, make in ELF_INPUTS.items():
        linkers = EDIT_LINKERS if input_name.startswith("edit_") else ELF_LINKERS
        for (name, cpu, prefix, mode) in linkers:
            if input_name == "raddbg" and name.startswith("bald_default"):
                continue
            out = "%s/%s/%s.out" % (O, input_name, name)
            lists.setdefault("%s.%s" % (input_name, mode), []).append(line(name, cpu, prefix + make(out)))
    for input_name in ("hello_pie", "hello_static", "sqlite_o", "sqlite_g", "synth_o"):
        for (name, cpu, prefix, mode) in EQ_LINKERS:
            out = "%s/%s/%s.eq.out" % (O, input_name, name)
            lists.setdefault("%s.%s" % (input_name, mode), []).append(line(name, cpu, prefix + ELF_INPUTS[input_name](out)))
    # The C++ -g lists again with one output at a time: every configuration writes the same path, so that the list's
    # outputs (up to 5 GB) don't pile up on tmpfs. bald's incremental configuration keeps its own output, which its
    # cache needs; GNU ld, gold, buster_l8 and bald's output reuse are left out to keep the hold short.
    skip = ("bfd_1t", "gold_1t", "gold_mt", "buster_l8", "bald_default")
    for input_name in ("synthcpp_g", "edit_synthcpp_g"):
        linkers = EDIT_LINKERS if input_name.startswith("edit_") else ELF_LINKERS
        for (name, cpu, prefix, mode) in linkers:
            if name in skip:
                continue
            out = "%s/%s/%s.out" % (O, input_name, name if name.startswith("bald_incremental") else "one")
            lists.setdefault("%s.one%s" % (input_name, mode), []).append(line(name, cpu, prefix + ELF_INPUTS[input_name](out)))
    for (directory, debug) in (("synth_pe_o", False), ("synth_pe_g", True)):
        for (name, cpu, prefix, suffix, mode) in PE_LINKERS:
            out = "%s/%s/%s.exe" % (O, directory, name)
            lists.setdefault("%s.%s" % (directory, mode), []).append(line(name, cpu, prefix + suffix + pe_args(directory, out, debug)))
    for key, lines in lists.items():
        with open(os.path.join(outdir, key + ".list"), "w") as handle:
            handle.write("\n".join(lines) + "\n")
    print("\n".join(sorted(lists)))


main()
