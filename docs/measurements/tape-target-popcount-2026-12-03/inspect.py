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



cases = {"masks": ("masks-base-zen.o","masks-head-zen.o"), "gnulib": ("gnu-base.o","gnu-head.o"), "glibc": ("frozen-stdbit-base.o","frozen-stdbit-head.o"), "control": ("control-base.o","control-head.o")}
with (root/"functions.tsv").open("w") as f:
    w=csv.writer(f,delimiter="\t",lineterminator="\n")
    w.writerow(["workload","function","base_bytes","head_bytes","base_instructions","head_instructions","base_popcnt","head_popcnt","bytes_identical"])
    for name,files in cases.items():
        base,head=(symbols(root/file) for file in files)
        assert set(base)==set(head)
        for fn,(_pos,code,ins) in base.items():
            _pos2,code2,ins2=head[fn]
            assert ins.count("popcnt")==0
            if name=="masks":
                if fn in {"earlier","without"}: assert code==code2
                else: assert ins2.count("popcnt")==1
            w.writerow([name,fn,len(code),len(code2),len(ins),len(ins2),ins.count("popcnt"),ins2.count("popcnt"),int(code==code2)])
