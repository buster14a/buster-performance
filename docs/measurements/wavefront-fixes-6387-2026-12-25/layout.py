# layout.py MAIN HEAD PROFILE: how far each function's page offset moved between two of layout.sh's lists, weighted by the cycles in PROFILE's
# first column (profile-p528.txt), and the functions that moved by more than 400 bytes. A sweep compares like with like only if few did.
import collections, sys


def functions(path):
    found = {}
    for line in open(path):
        words = line.split()
        if len(words) == 4:
            found.setdefault(words[3], int(words[0], 16))
    return found


weights = {line.split()[-1]: float(line.split()[0]) for line in open(sys.argv[3]) if not line.startswith("#")}
for driver in ("cc", "opt"):
    a = functions(f"{sys.argv[1]}.{driver}")
    b = functions(f"{sys.argv[2]}.{driver}")
    share = collections.Counter()
    far = []
    for name, cycles in weights.items():
        if name in a and name in b:
            moved = (b[name] - a[name]) % 4096
            moved = min(moved, 4096 - moved)
            share["same" if moved == 0 else "up to 64" if moved <= 64 else "up to 400" if moved <= 400 else "further"] += cycles
            if moved > 400:
                far.append((cycles, name, b[name] - a[name]))
    total = sum(share.values())
    print(driver, ", ".join(f"{kind}: {100 * share[kind] / total:.1f}%" for kind in ("same", "up to 64", "up to 400", "further")))
    for cycles, name, moved in sorted(far, reverse=True)[:12]:
        print(f"    {100 * cycles / total:5.2f}% {name} {moved:+}")
