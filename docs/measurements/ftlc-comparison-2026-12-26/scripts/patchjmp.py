# patchjmp.py IN.o OUT.o FUNCTION: every direct `jmp` of FUNCTION whose target is an indirect jump through a register becomes that
# jump itself. The code keeps its size and addresses (int3 fills the rest), so only the jumps differ.
import re, subprocess, sys
src, dst, fn = sys.argv[1:4]
dis = subprocess.run(["objdump", "-d", f"--disassemble={fn}", src], capture_output=True, text=True).stdout
sec = subprocess.run(["readelf", "-SW", src], capture_output=True, text=True).stdout
off = int(re.search(r"\] \.text\s+PROGBITS\s+\S+\s+(\S+)", sec).group(1), 16); d = bytearray(open(src, "rb").read()); ind = {}; jumps = []
for l in dis.splitlines():
    m = re.match(r"\s*([0-9a-f]+):\s+((?:[0-9a-f]{2} )+)\s*(\S+)\s*(.*)", l)
    if not m: continue
    a, b, op, arg = int(m.group(1), 16), bytes.fromhex(m.group(2)), m.group(3), m.group(4)
    if op == "jmp" and re.match(r"\*%\w+$", arg): ind[a] = b
    elif op == "jmp" and not arg.startswith("*"): jumps.append((a, b, int(arg.split()[0], 16)))
n = 0
for a, b, t in jumps:
    if t in ind and len(b) >= len(ind[t]):
        assert bytes(d[off + a:off + a + len(b)]) == b
        d[off + a:off + a + len(b)] = ind[t] + b"\xcc" * (len(b) - len(ind[t])); n += 1
open(dst, "wb").write(d); print(fn, "indirect jumps", len(ind), "direct jumps to them changed", n)
