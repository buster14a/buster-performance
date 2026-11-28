# reduce_pair.py FILE A B [tokdump options]: shrinks FILE while tokdump A and B both give whole streams that differ.
import subprocess, sys, os
S = os.path.dirname(os.path.abspath(__file__))
path, A, B = sys.argv[1:4]; opts = sys.argv[4:]
tmp = path + '.try.c'
def run(tool, data):
    open(tmp, 'wb').write(data)
    try:
        return subprocess.run([os.environ.get('DEV', '/scratch/dev') + '/' + tool, '--noplace', '-I', os.environ.get('FUZZ', '/scratch/fuzz') + '/inc'] + opts + [tmp], capture_output=True, timeout=5).stdout
    except subprocess.TimeoutExpired:
        return None
def interesting(data):
    a = run(A, data); b = run(B, data)
    if a is None or b is None: return False
    return a.strip().endswith(b'bail -') and b.strip().endswith(b'bail -') and a != b
def ddmin(units, join):
    n = 2
    while len(units) >= 2:
        chunk = max(1, len(units) // n); reduced = False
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
bs = [bytes([b]) for b in b''.join(lines)]
bs = ddmin(bs, lambda u: b''.join(u))
open(path + '.min', 'wb').write(b''.join(bs)); os.remove(tmp)
print(b''.join(bs).decode('latin-1'))
