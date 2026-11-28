# reduce_clang.py FILE [clangcmp options]: shrinks FILE while the head front's stream and clang's are both whole and
# differ (clangcmp.sh says DIFFERS with both bail -). Lines first, then bytes. Writes FILE.min.
import subprocess, sys, os
S = os.path.dirname(os.path.abspath(__file__))  # clangcmp.sh beside it; DEV and FUZZ as clangcmp.sh reads them
path = sys.argv[1]; opts = sys.argv[2:]
tmp = path + '.try.c'
def interesting(data):
    open(tmp, 'wb').write(data)
    try:
        out = subprocess.run([S + '/clangcmp.sh', tmp] + opts, capture_output=True, timeout=20).stdout.decode('latin-1')
    except subprocess.TimeoutExpired:
        return False
    if not out.startswith('DIFFERS'): return False
    parts = out.split('|')
    return len(parts) >= 3 and parts[0].rstrip().endswith('bail -') and parts[1].strip().endswith('bail -') and (os.environ.get('ANY') is not None or ' 2 ' in parts[2][:30])
def ddmin(units, join):
    n = 2
    while len(units) >= 2:
        chunk = max(1, len(units) // n)
        reduced = False
        for i in range(0, len(units), chunk):
            cand = units[:i] + units[i + chunk:]
            if interesting(join(cand)):
                units = cand; n = max(n - 1, 2); reduced = True; break
        if not reduced:
            if chunk == 1: break
            n = min(n * 2, len(units))
    return units
data = open(path, 'rb').read()
assert interesting(data), 'not interesting'
lines = data.split(b'\n'); lines = [l + b'\n' for l in lines[:-1]] + ([lines[-1]] if lines[-1] else [])
lines = ddmin(lines, lambda u: b''.join(u))
data = b''.join(lines)
bs = [bytes([b]) for b in data]
bs = ddmin(bs, lambda u: b''.join(u))
open(path + '.min', 'wb').write(b''.join(bs))
os.remove(tmp)
print(b''.join(bs).decode('latin-1'))
