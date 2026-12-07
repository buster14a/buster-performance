# groupcensus.py ARCHIVE...: per archive member that has a COMDAT group section, the count of its allocated sections of
# nonzero size (the sections a linker lays out), from `readelf -S -W`; then the distribution of those counts.
import collections
import re
import subprocess
import sys

for archive in sys.argv[1:]:
    text = subprocess.run(["readelf", "-S", "-W", archive], capture_output=True, text=True).stdout
    members = collections.OrderedDict()
    member = None
    for line in text.splitlines():
        if line.startswith("File: "):
            member = line.split("(", 1)[1].rstrip(")") if "(" in line else line[6:]
            members[member] = [0, 0]
            continue
        found = re.match(r"\s*\[\s*\d+\]\s+(\S*)\s+(\S+)\s+[0-9a-f]+\s+[0-9a-f]+\s+([0-9a-f]+)\s+[0-9a-f]+\s+(\S*)", line)
        if found and member is not None:
            name, kind, size, flags = found.groups()
            if kind == "GROUP":
                members[member][0] += 1
            elif "A" in flags and int(size, 16) != 0:
                members[member][1] += 1
    grouped = {m: v for m, v in members.items() if v[0] != 0}
    counts = collections.Counter(v[1] for v in grouped.values())
    print(archive, "members", len(members), "with a group", len(grouped))
    for sections in sorted(counts):
        print("  allocated sections", sections, "members", counts[sections])
