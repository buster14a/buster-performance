# Count the production (untraced) drivers' instructions and hash their objects. Objects stay in OBJ; nothing is deleted.
import hashlib, os, subprocess, sys

B = os.path.dirname(os.path.abspath(__file__))
OBJ = B + "/leanobj"
os.makedirs(OBJ, exist_ok=True)
R = subprocess.check_output(["clang", "-print-resource-dir"], text=True).strip()
RAD = ["-c", "-w", "-DBUILD_DEBUG=1", "-D_GNU_SOURCE", "-D_USE_MATH_DEFINES", "-Dstrdup=_strdup", "-Dgnu_printf=printf",
       "-DLNX_WM_ICON=1", '-DBUILD_GIT_HASH="5b0d5f6"', "-DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103",
       "-nostdinc", "-I../src", "-I../local", "-I/usr/include/freetype2", "-I/usr/include/libpng16", "-isystem", R + "/include",
       "-isystem", "/usr/include/x86_64-linux-gnu", "-isystem", "/usr/include"]
SRC = {"raddbg": "../src/raddbg/raddbg_main.c", "radbin": "../src/radbin/radbin_main.c", "lnk": "../src/linker/lnk.c"}
for u in SRC:
    for v in sys.argv[1:]:
        o = f"{OBJ}/{v}.{u}.o"
        t = f"{B}/out/lean-{v}.{u}.tsv"
        subprocess.run(["setarch", "x86_64", "-R", B + "/dl/sde/pinkit/pin", "-t", B + "/tool/obj-intel64/icount.so", "-o", t, "--",
                        f"{B}/bin/lean-{v}"] + RAD + [SRC[u], "-o", o], cwd=B + "/inputs/raddebugger/build", check=True,
                       env={"PATH": "/usr/bin", "HOME": "/root"})
        rows = [l.split("\t") for l in open(t)][1:]
        total = sum(int(r[2]) for r in rows) / 1e6
        pick = {r[0]: int(r[2]) / 1e6 for r in rows if r[0] in ("wf_skip_attr_cold", "wf_parse_enum_body_cold", "wf_census_skip")}
        print(u, v, f"{total:.2f} M", hashlib.sha256(open(o, "rb").read()).hexdigest()[:16], pick)
