"""Count mispredicted retired branches in one three-placement perf IBS capture.
Layout follows wavefront-4961-body-mispredicts-2026-12-22/scripts/ibsread.c.
Read only the single-event format used by job.sh. Keep executable offsets only.
"""
import collections
import mmap
import re
import struct
import subprocess
import sys
from pathlib import Path


def tool(*args):
    return subprocess.check_output(args, text=True)


exe = ["bin/stock" + str(p) for p in (0, 512, 1024)]
sites = {x: collections.Counter() for x in exe}
samples = collections.Counter()
load_bias = {}
with open(sys.argv[1], "rb") as file, mmap.mmap(file.fileno(), 0, access=mmap.ACCESS_READ) as data:
    assert data[:8] == b"PERFILE2"
    attr, attr_bytes, pos, size = struct.unpack_from("<4Q", data, 24)
    assert attr_bytes == struct.unpack_from("<Q", data, 16)[0]
    fields = struct.unpack_from("<Q", data, attr + 24)[0]
    # The identifier and eight scalar fields (if present) precede PERF_SAMPLE_RAW.
    mask = (1 << 16) | 0x3cf
    assert fields & (1 << 10) and not fields & 0x30
    skip = 8 * (fields & mask).bit_count()
    counts = collections.Counter()
    end = pos + size
    active = None
    while pos < end:
        kind, _, length = struct.unpack_from("<IHH", data, pos)
        assert length >= 8 and pos + length <= end
        p = pos + 8
        counts[kind] += 1
        if kind == 10:  # MMAP2
            name = data[p+64:pos+length].split(b"\0", 1)[0].decode(errors="replace")
            for x in exe:
                if name.endswith("/" + x) and struct.unpack_from("<I", data, p + 56)[0] & 4:
                    pid = struct.unpack_from("<I", data, p)[0]
                    addr, span, off = struct.unpack_from("<3Q", data, p + 8)
                    active = x
                    # The text segment's ELF address can differ from its file offset.
                    text, = [l.split() for l in tool("readelf", "-Wl", x).splitlines()
                             if "LOAD" in l and " R E " in l]
                    load_bias[x] = addr - off - int(text[2], 16) + int(text[1], 16)
        if kind == 9 and active:
            # One task at a time. Exclude shell, library and kernel samples.
            if fields & 2:
                at = p + (8 if fields & (1 << 16) else 0) + (8 if fields & 1 else 0)
                if struct.unpack_from("<I", data, at)[0] != pid:
                    pos += length
                    continue
            assert p + skip + 32 <= pos + length
            rip, opdata = struct.unpack_from("<QQ", data, p + skip + 16)
            if addr <= rip < addr + span and not opdata & (1 << 38):
                samples[active] += 1
                if (opdata >> 36) & 3 == 3:  # OpBrnRet and OpBrnMisp
                    sites[active][rip - load_bias[active]] += 1
        pos += length
    print("sample_type", hex(fields), "total", counts[9], "lost", counts[2], counts[13], "throttle", counts[5])
    assert not (counts[2] or counts[13] or counts[5])
    assert len(load_bias) == 3

# Resolve only offsets in the original executable, with both enclosing and
# inlined names. Keep the opcode for reviewing compiler-moved comparisons.
with open("out/ibs.tsv", "w") as out:
    print("pad", "pc", "symbol", "offset", "op", "samples", "source", sep="\t", file=out)
    for x in exe:
        print(x, "ops", samples[x], "mispredicted", sum(sites[x].values()))
        assert sum(sites[x].values()) > 100
        symbol = {}
        for line in tool("nm", "-nS", x).splitlines():
            parts = line.split()
            if len(parts) != 4 or parts[2] not in ("t", "T"):
                continue
            start, size = int(parts[0], 16), int(parts[1], 16)
            for pc in sites[x]:
                if start <= pc < start + size:
                    symbol[pc] = (parts[3], pc - start)
        insns = {}
        for line in tool("objdump", "-d", "--no-show-raw-insn", x).splitlines():
            m = re.match(r"^\s*([0-9a-f]+):\s+(\S+)", line)
            if m:
                insns[int(m[1], 16)] = m[2]
        lookup = tool("addr2line", "-aife", x, *map(hex, sites[x]))
        src = {}
        for line in lookup.splitlines():
            if line.startswith("0x"):
                pc = int(line, 16)
                src[pc] = []
            elif ":" in line:
                src[pc].append(Path(line).name.split(" ")[0])
        for pc, hits in sites[x].most_common():
            name, off = symbol.get(pc, ("?", pc))
            print(x[9:], hex(pc), name, hex(off), insns.get(pc, "?"), hits,
                  ",".join(src[pc]), sep="\t", file=out)
