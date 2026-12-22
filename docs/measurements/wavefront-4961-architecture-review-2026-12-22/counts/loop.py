# loop.py BINARY FUNCTION...: counts the instructions of a function's one loop in its disassembly.
import re, subprocess, sys
text = subprocess.run(['objdump', '-d', '--no-show-raw-insn', sys.argv[1]], capture_output=True, text=True, check=True).stdout
for name in sys.argv[2:]:
    body = re.search(r'^[0-9a-f]+ <' + name + r'>:\n(.*?)\n\n', text, re.S | re.M)[1]
    code = [(int(m[1], 16), m[2], m[3]) for m in re.finditer(r'^\s*([0-9a-f]+):\s+(\S+)[ \t]*(.*)$', body, re.M)]
    back = [(int(arg.split()[0], 16), at) for at, op, arg in code if op.startswith('j') and int(arg.split()[0], 16) <= at]
    assert len(back) == 1, (name, 'has', len(back), 'loops')
    loop = [c for c in code if back[0][0] <= c[0] <= back[0][1]]
    print(f"{name}: {len(loop)} instructions, {sum('perm' in c[1] for c in loop)} of them byte permutes")
