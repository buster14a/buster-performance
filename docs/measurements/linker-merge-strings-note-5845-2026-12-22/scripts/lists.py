#!/usr/bin/env python3
# lists.py: one linkbench list per input. Base and head, two fresh copies of each (the A/A control), each on one lane on
# CPU 2 (_1t) and on default lanes on any CPU (_mt), without --merge-strings; pie_o has it as well (_ms).
import os
T = os.path.expanduser("~/buster-fast-bench/5845-claude"); I = T + "/inputs"; O = "/dev/shm/5845-claude"
GCC = "/usr/bin/../lib64/gcc/x86_64-pc-linux-gnu/16"; LIB64 = GCC + "/../../../../lib64"
SEARCH = ["-L" + GCC, "-L" + LIB64, "-L/lib/../lib64", "-L/usr/lib64", "-L/lib", "-L/usr/lib"]
LIBS = ["-lgcc", "--as-needed", "-lgcc_s", "--no-as-needed", "-lc", "-lgcc", "--as-needed", "-lgcc_s", "--no-as-needed"]
def link(inputs, out, pie):
    return (["--hash-style=gnu", "--build-id", "--eh-frame-hdr", "-m", "elf_x86_64"] + (["-pie"] if pie else ["-no-pie"]) +
            ["-dynamic-linker", "/lib64/ld-linux-x86-64.so.2", "-o", out, LIB64 + ("/Scrt1.o" if pie else "/crt1.o"), LIB64 + "/crti.o",
             GCC + ("/crtbeginS.o" if pie else "/crtbegin.o")] + SEARCH + inputs + LIBS + [GCC + ("/crtendS.o" if pie else "/crtend.o"), LIB64 + "/crtn.o"])
N = ["u%d.o" % i for i in range(512)] + ["m.o"]
for name in ("hello", "pie_o", "pie_g", "abs_o"):
    objects = [I + "/hello/hello.o"] if name == "hello" else [I + "/" + name + "/" + n for n in N]
    with open(T + "/lists/" + name + ".list", "w") as f:
        for mode, cpu, lanes in (("1t", "2", ["--lanes", "1"]), ("mt", "all", [])):
            for build in ("base", "head"):
                for copy in "ab":
                    for ms in ([False, True] if name in ("pie_o", "abs_o") and copy == "a" else [False]):
                        label = "%s-%s%s_%s" % (build, copy, "-ms" if ms else "", mode)
                        out = "%s/%s-%s%s.out" % (O, name, build, "-ms" if ms else "")
                        f.write("\t".join([label, cpu, T, T + "/bin/%s-%s" % (build, copy)] + (["--merge-strings"] if ms else []) + lanes +
                                          link(objects, out, name != "abs_o")) + "\n")
