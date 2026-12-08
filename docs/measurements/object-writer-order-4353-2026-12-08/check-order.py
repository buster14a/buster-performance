import re
import sys


def read_sections(path):
    sections = {}
    current = None
    for line in open(path):
        header = re.match(r"Relocation section '([^']+)' at offset .* contains (\d+) entries", line)
        if header:
            current = header.group(1)
            sections[current] = []
            continue
        if line.strip() == "":
            current = None
            continue
        if current is None or not current.startswith(".rela.debug"):
            continue
        fields = line.split()
        if fields and re.fullmatch(r"[0-9a-fA-F]+", fields[0]):
            sections[current].append(int(fields[0], 16))
    return sections


def report(label, path):
    sections = read_sections(path)
    print(label)
    print("  section                entries  out-of-order steps  duplicates")
    for name in sorted(sections):
        offsets = sections[name]
        steps = sum(1 for a, b in zip(offsets, offsets[1:]) if b < a)
        dupes = len(offsets) - len(set(offsets))
        print("  %-22s %7d  %18d  %10d" % (name, len(offsets), steps, dupes))
    if not sections:
        print("  (no .rela.debug* sections found)")


for label, path in (("base", sys.argv[1]), ("after", sys.argv[2])):
    report(label, path)
