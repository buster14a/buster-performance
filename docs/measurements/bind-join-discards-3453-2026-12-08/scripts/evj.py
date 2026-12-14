# Reads `perf script -D` of an ibs_op recording: per IbsOpRip, the samples and the sums of TagToRetCtr - CompToRetCtr
# (the op's own time from tag to completion) and of CompToRetCtr (its wait for older ops to retire).
import re
import sys

ops = {}
rip = None
for line in sys.stdin:
    if line.startswith("IbsOpRip:"):
        rip = line.split()[1].lstrip("0")
    elif line.startswith("ibs_op_data:") and rip is not None:
        found = re.search(r"CompToRetCtr\s+(\d+)\s+TagToRetCtr\s+(\d+)", line)
        if found:
            completion = int(found.group(1))
            tag = int(found.group(2))
            entry = ops.setdefault(rip, [0, 0, 0])
            entry[0] += 1
            entry[1] += tag - completion
            entry[2] += completion
        rip = None
for rip, (count, own, waited) in ops.items():
    if rip.startswith("4f") or rip.startswith("32"):
        print(rip, count, own, waited)
