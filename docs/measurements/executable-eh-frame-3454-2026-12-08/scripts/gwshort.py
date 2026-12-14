import re,sys
# gwshort.py SUMMARY: gwsum.py's rows, a shape's short name, FDEs an atom, the pass, base and head medians (ns per
# FDE), the range of head/base over the same placement and round, and of the placements' medians' ratios.
short={"a CIE and its FDEs":"plain","two CIEs, half the FDEs with an LSDA":"half","two CIEs, an FDE in 16 with an LSDA":"few","a CIE with a personality, every FDE with an LSDA":"all","a CIE with a personality, two FDEs in three with an LSDA":"some","two CIEs, no LSDA":"two"}
for line in open(sys.argv[1]):
    m=re.match(r"unwind shapes, (.*?) (\d+) FDEs an atom, (\w+)\s+([\d.]+)\s+([\d.]+)\s+pairs ([\d.]+-[\d.]+)\s+placements ([\d.]+-[\d.]+) n=(\d+)(.*)",line)
    if not m: print(line.strip()); continue
    print(f"{short[m.group(1)]:5s} {m.group(2):>5s} {m.group(3):7s} {m.group(4):>7s} {m.group(5):>7s}  {m.group(6)}  {m.group(7)}{m.group(9)}")
