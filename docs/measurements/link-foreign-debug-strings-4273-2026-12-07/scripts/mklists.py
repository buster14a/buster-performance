#!/usr/bin/env python3
# Writes timing lists for linkbench from the linker comparison's lists (buster#4273's record): for each input and mode
# (1t: one thread on CPU 2; mt: default threads on every CPU), one line per buster build given as LABEL=COMPILER, each
# with EXTRA options if LABEL=COMPILER:OPT,OPT..., and the reference linkers named with --others, all writing ONE
# output path per list, so that one output at a time is on tmpfs; or with --own each its own path, so that every
# timed link writes over its own configuration's last output, as a rebuild does (configurations whose outputs' sizes
# differ otherwise pay for, or are spared, each other's pages: link-foreign writes over an existing file in place).
#
# usage: mklists.py SOURCE_LISTS OUT_LISTS OUTPUT_DIR [--others bald,wild,mold,lld] [--equal] [--own] LABEL=COMPILER[:OPTS]...
import sys, os

source, out, output_dir = sys.argv[1:4]
others = []
equal = False
own = False
builds = []
for argument in sys.argv[4:]:
    if argument.startswith("--others"):
        others = argument.split("=", 1)[1].split(",") if "=" in argument else []
    elif argument == "--equal":
        equal = True
    elif argument == "--own":
        own = True
    else:
        label, rest = argument.split("=", 1)
        compiler, _, options = rest.partition(":")
        builds.append((label, compiler, [o for o in options.split(",") if o]))

inputs = {
    "hello_pie": ("hello_pie.mt", "hello_pie.1t"),
    "hello_static": ("hello_static.mt", "hello_static.1t"),
    "sqlite_o": ("sqlite_o.mt", "sqlite_o.1t"),
    "sqlite_g": ("sqlite_g.mt", "sqlite_g.1t"),
    "raddbg": ("raddbg.mt", "raddbg.1t"),
    "synth_o": ("synth_o.mt", "synth_o.1t"),
    "synth_static": ("synth_static.mt", "synth_static.1t"),
    "synth_g": ("synth_g.mt", "synth_g.1t"),
    "buster_self": ("buster_self.mt", "buster_self.1t"),
    "synthcpp_o": ("synthcpp_o.mt", "synthcpp_o.1t"),
    "synthcpp_g": ("synthcpp_g.mt", "synthcpp_g.1t"),
}
os.makedirs(out, exist_ok=True)
for name, (mt, one) in inputs.items():
    for mode, base in (("mt", mt), ("1t", one)):
        path = os.path.join(source, base + ".list")
        if not os.path.exists(path):
            continue
        lines = [line.rstrip("\n").split("\t") for line in open(path) if line.strip() and not line.startswith("#")]
        by_name = {fields[0]: fields for fields in lines}
        suffix = "_1t" if mode == "1t" else ""
        ours = by_name.get("buster" + suffix)
        if ours is None:
            continue
        shared = os.path.join(output_dir, name, "one.out")

        def with_output(fields, label=None):
            fields = list(fields)
            at = fields.index("-o")
            fields[at + 1] = os.path.join(output_dir, name, (label or fields[0]) + ".out") if own else shared
            return fields

        rows = []
        for other in others:
            fields = by_name.get(other + suffix)
            if fields is not None:
                rows.append(with_output(fields))
        for label, compiler, options in builds:
            fields = with_output(ours, label + suffix)
            fields[0] = label + suffix
            fields[3] = compiler
            at = fields.index("link-foreign")
            fields[at + 1:at + 1] = options
            rows.append(fields)
            if equal:
                fields = list(fields)
                fields[0] = label + "_eq" + suffix
                fields[at + 1:at + 1] = ["--merge-strings", "--dedup-unwind"]
                rows.append(fields)
        with open(os.path.join(out, "%s.%s.list" % (name, mode)), "w") as file:
            for fields in rows:
                file.write("\t".join(fields) + "\n")
