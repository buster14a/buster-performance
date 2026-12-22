#!/usr/bin/env python3
# lists2.py: per input and mode (1t: one lane on CPU 2; mt: default lanes, any CPU), both builds at every placement, no --merge-strings.
import re
src = open("scripts/lists.py").read().split("for name in (")[0]; exec(src)
for name in ("hello", "pie_o", "pie_g", "abs_o"):
    objects = [I + "/hello/hello.o"] if name == "hello" else [I + "/" + name + "/" + n for n in N]
    for mode, cpu, lanes in (("1t", "2", ["--lanes", "1"]), ("mt", "all", [])):
        with open("%s/lists/%s_%s.list" % (T, name, mode), "w") as f:
            for n in (0, 16, 32, 48, 1040, 2080, 3120, 5136):
                for build in ("base", "head"):
                    f.write("\t".join(["%s-%d" % (build, n), cpu, T, "%s/placed/%s-%d" % (T, build, n)] + lanes +
                                      link(objects, "%s/%s-%s.out" % (O, name, build), name != "abs_o")) + "\n")
