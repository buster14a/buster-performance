# Reads `perf script -D` of an ibs_op recording: per IbsOpRip, the samples, the loads among them, those a store
# forwarded to (DcStToLdFwd), those whose forward was cancelled (DcStToLdCan), and the sum of each op's own time from
# tag to completion.
import re
import sys

ops = {}
rip = None
own = 0
for line in sys.stdin:
    if line.startswith("IbsOpRip:"):
        rip = line.split()[1].lstrip("0")
    elif line.startswith("ibs_op_data:") and rip is not None:
        found = re.search(r"CompToRetCtr\s+(\d+)\s+TagToRetCtr\s+(\d+)", line)
        own = int(found.group(2)) - int(found.group(1)) if found else 0
    elif line.startswith("ibs_op_data3:") and rip is not None:
        load = re.search(r"LdOp\s+(\d)", line)
        forward = re.search(r"StToLdFwd\s+(\d)", line)
        cancel = re.search(r"StToLdCan\s+(\d)", line)
        entry = ops.setdefault(rip, [0, 0, 0, 0, 0])
        entry[0] += 1
        entry[1] += int(load.group(1)) if load else 0
        entry[2] += int(forward.group(1)) if forward else 0
        entry[3] += int(cancel.group(1)) if cancel else 0
        entry[4] += own
        rip = None
for rip, entry in ops.items():
    print(rip, *entry)
