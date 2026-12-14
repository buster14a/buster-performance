# Reads `perf script -D` of an ibs_op recording (-d): the load ops whose store-to-load forward was cancelled
# (IbsOpData3 bit 12, DcStToLdCan) and those that forwarded (bit 11), per IbsOpRip, with the low 12 bits of a few of
# the cancelled loads' data addresses and their widths (bits 22-25... printed by perf as OpMemWidth where it does).
import re
import sys

ops = {}
rip = None
data3 = None
for line in sys.stdin:
    if line.startswith("IbsOpRip:"):
        rip = line.split()[1].lstrip("0")
        data3 = None
    elif line.startswith("ibs_op_data3:") and rip is not None:
        data3 = int(line.split()[1], 16)
    elif line.startswith("IbsDCLinAd:") and rip is not None and data3 is not None:
        address = int(line.split()[1], 16)
        load = data3 & 1
        forwarded = (data3 >> 11) & 1
        cancelled = (data3 >> 12) & 1
        entry = ops.setdefault(rip, [0, 0, 0, []])
        entry[0] += load
        entry[1] += forwarded
        entry[2] += cancelled
        if cancelled and len(entry[3]) < 6:
            entry[3].append("%x" % (address & 0xffffff))
        rip = None
for rip, (loads, forwarded, cancelled, addresses) in ops.items():
    if len(rip) <= 8 and (cancelled != 0 or forwarded != 0):
        print(rip, loads, forwarded, cancelled, ",".join(addresses))
