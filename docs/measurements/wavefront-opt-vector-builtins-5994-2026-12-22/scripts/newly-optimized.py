# which.py: radbin's functions that take -O0's code from the base driver, with their sizes in both objects
import re, subprocess
S = '/tmp/claude-0/s/624688678718/scratchpad'
A = S + '/ab6'
JOB = subprocess.run(['bash', '-c', 'source ./one.sh rad2; echo "$W"; printf "%s\\n" "${J[@]}"'], cwd=A, capture_output=True, text=True).stdout.split('\n')
work, args = A + '/' + JOB[0], [a for a in JOB[1:] if a]


def sizes(path):
    out = subprocess.run(['nm', '-S', path], capture_output=True, text=True).stdout
    return {f[3]: int(f[1], 16) for f in (l.split() for l in out.split('\n')) if len(f) == 4}


report = subprocess.run([A + '/f2/opt-base', *args, '--opt-report', '-o', S + '/w/b2.o'], cwd=work, capture_output=True, text=True).stderr
subprocess.run([A + '/f2/opt-head', *args, '-o', S + '/w/h2.o'], cwd=work, check=True)
base, head = sizes(S + '/w/b2.o'), sizes(S + '/w/h2.o')
rows = re.findall(r"'([^']+)' takes -O0's code: (.*)", report)
print(len(rows), 'functions;', len(head), 'symbols')
for name, why in rows:
    print(f"{name:44} main {base.get(name, 0):6} head {head.get(name, 0):6}  {why.replace(chr(97) + ' builtin B1 doesn' + chr(39) + 't know, ', '')}")
