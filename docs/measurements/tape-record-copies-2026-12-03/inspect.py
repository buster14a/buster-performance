import csv
from pathlib import Path
import re
import struct
import subprocess
import sys

root = Path(sys.argv[1] if len(sys.argv) > 1 else ".").resolve()


def symbols(obj):
    functions = {}
    data = obj.read_bytes()
    shoff = struct.unpack_from("<Q", data, 40)[0]
    shsize, count, names = struct.unpack_from("<HHH", data, 58)
    headers = [struct.unpack_from("<IIQQQQIIQQ", data, shoff + i*shsize) for i in range(count)]
    pos, size = headers[names][4:6]
    strings = data[pos:pos+size]
    text = next(h for h in headers if strings[h[0]:strings.index(b"\0", h[0])] == b".text")
    section = data[text[4]:text[4]+text[5]]
    rows = subprocess.check_output(["nm", "-S", "--format=posix", obj], text=True).splitlines()
    for row in rows:
        cols = row.split()
        if len(cols) == 4 and cols[1] in ("t", "T"):
            pos, length = [int(x, 16) for x in cols[2:]]
            functions[cols[0]] = (pos, section[pos:pos+length], [])
    current = None
    dis = subprocess.check_output(["objdump", "-d", "-M", "intel", "--no-show-raw-insn", obj], text=True)
    for row in dis.splitlines():
        label = re.match(r"^[0-9a-f]+ <(.+)>:$", row)
        if label:
            current = functions.get(label[1])
        else:
            op = re.match(r"^\s*([0-9a-f]+):\s+([a-z.0-9]+)", row)
            if op and current and int(op[1], 16) < current[0] + len(current[1]):
                current[2].append(op[2])
    return functions


def pair(basename):
    return [symbols(root / (basename + "-" + side + ".o")) for side in ("base", "head")]


with (root / "functions.tsv").open("w") as file:
    writer = csv.writer(file, delimiter="\t", lineterminator="\n")
    writer.writerow(("workload", "function", "base_bytes", "head_bytes", "base_instructions", "head_instructions", "head_movdqu", "machine_bytes_identical"))
    for name in ("records", "row-8", "row-24", "row-64", "sqlite"):
        base, head = pair(name)
        assert set(base) == set(head)
        for key, (_, body, ops) in base.items():
            _, body2, ops2 = head[key]
            if name == "records":
                size = int(key[5:])
                if 16 <= size <= 64:
                    assert ops2.count("movdqu") == 2*(size//16)
                    assert len(ops)-len(ops2) == 2*(size//16)
                else:
                    assert body == body2
            writer.writerow((name, key, len(body), len(body2), len(ops), len(ops2), ops2.count("movdqu"), int(body==body2)))
