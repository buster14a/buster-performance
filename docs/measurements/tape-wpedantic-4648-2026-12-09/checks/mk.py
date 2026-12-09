import os, subprocess, sys, tempfile, shutil
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from cases import HEADERS, CASES
clang = sys.argv[1]
root = tempfile.mkdtemp()
for d in ("sub", "inc", "sys"):
    os.mkdir(os.path.join(root, d))
for path, text in HEADERS.items():
    open(os.path.join(root, path), "w").write(text)
def c(s):
    return '"' + s.replace("\\", "\\\\").replace('"', '\\"').replace("\t", "\\t").replace("\n", "\\n") + '"'
out = []
for case in CASES:
    name, source, leaves = case[0], case[1], case[2]
    extra = case[3] if len(case) > 3 else []
    blank = 0
    if source is None:
        blank = 12345
        source = "int f(int a, int b) { return b; }\n"
    open(os.path.join(root, "unit.c"), "w").write("\n" * blank + source)
    r = subprocess.run([clang, "-c", "-Wall", "-Wextra"] + extra + ["-I", os.path.join(root, "inc"), "-isystem", os.path.join(root, "sys"), os.path.join(root, "unit.c"), "-o", "/dev/null"], capture_output=True, text=True)
    said = r.stderr.replace(root, "$R")
    out.append("    {\n        .name = %s,\n        .source =\n" % c(name))
    for line in source.splitlines(True) or [""]:
        out.append("            %s\n" % c(line))
    out.append("        ,\n")
    if blank:
        out.append("        .blank_lines = %d,\n" % blank)
    if leaves:
        out.append("        .leaves = %s,\n" % c(leaves))
    else:
        out.append("        .said =\n")
        lines = said.splitlines(True) or [""]
        for line in lines:
            out.append("            %s\n" % c(line))
        out.append("        ,\n")
    out.append("    },\n")
shutil.rmtree(root)
sys.stdout.write("".join(out))
