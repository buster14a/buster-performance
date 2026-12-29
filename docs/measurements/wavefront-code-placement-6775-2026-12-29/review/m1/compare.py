"""Compare exact addresses and linked bytes from file-backed executable LOADs."""

from pathlib import Path
import struct
import subprocess
import sys


def output(*args):
    return subprocess.check_output(args, text=True).splitlines()


def read(path, names):
    data = path.read_bytes()
    if data[:6] != b"\x7fELF\x02\x01":
        raise ValueError(f"{path}: expected little-endian ELF64")
    phoff, = struct.unpack_from("<Q", data, 32)
    ents, count = struct.unpack_from("<HH", data, 54)
    loads = []
    for i in range(count):
        kind, flags, offset, addr, _, size = struct.unpack_from("<IIQQQQ", data, phoff + i * ents)
        if kind == 1 and flags & 1:
            loads.append((addr, addr + size, offset))
    result = {}
    for line in output("nm", "-S", "--defined-only", path):
        fields = line.split()
        if len(fields) != 4 or fields[3] not in names:
            continue
        va, size = int(fields[0], 16), int(fields[1], 16)
        name = fields[3]
        if name in result or not size:
            raise ValueError(f"{path}: duplicate or empty {name}")
        for lo, hi, offset in loads:
            if lo <= va and va + size <= hi:
                start = offset + va - lo
                result[name] = (va, data[start:start + size])
                break
    if missing := names - result.keys():
        raise ValueError(f"{path}: missing executable ranges for {missing}")
    return result


def compare(a, b, names):
    moved = changed = 0
    for name in names:
        va, before = a[name]
        vb, after = b[name]
        moved += va != vb
        changed += abs(len(before) - len(after)) + sum(x != y for x, y in zip(before, after))
    return moved, changed


pad = sys.argv[1]
p = Path("head") / ("p" + pad)
tracked = {"wf_lower_function", "wf_eval_expr", "wf_lower_function_body_fast", "wf_lex_tile_core",
           "wf_pp_expand_raw_to_tile", "wf_encode_flush", "wf_handle_directive",
           "wf_warp_inactive_if", "wf_cc_start"}
names = {"wf_cc_start"}
for row in output("objdump", "-t", p / "buster-cc.o"):
    fields = row.split()
    if len(fields) == 6 and fields[2] == "F" and fields[3].startswith((".text.wf_hot_", ".text.wf_warm_")):
        names.add(fields[5])
if len(names) != 229 or not tracked <= names:
    raise ValueError(f"p{pad}: unexpected symbol set ({len(names)})")

images = ["plain", "buster-cc", "dbg4160", "wf_cc_dbg.joint", "dbg4160.joint"]
code = {name: read(p / name, names) for name in images}
for a, b in [("plain", "buster-cc"), ("buster-cc", "dbg4160"), ("plain", "wf_cc_dbg.joint"),
             ("plain", "dbg4160.joint"), ("wf_cc_dbg.joint", "dbg4160.joint")]:
    row = compare(code[a], code[b], tracked) + compare(code[a], code[b], names)
    print(pad, a, b, len(names), *row, sep="\t")
    if row[2] or (b.endswith(".joint") and row[3]):
        raise ValueError(f"p{pad} {a} -> {b}: {[k for k in names if code[a][k] != code[b][k]]}")

if pad in ("0", "528"):
    old = read(Path("base") / p.name / "buster-cc", tracked)
    with open("source.tsv", "a") as out:
        for image in ("plain", "wf_cc_dbg.joint"):
            moved = sorted(k for k in tracked if old[k][0] != code[image][k][0])
            print(pad, image, *compare(old, code[image], tracked), ",".join(moved), sep="\t", file=out)
