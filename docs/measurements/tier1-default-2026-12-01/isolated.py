"""Measure the as-linked Zen 5 kernels in separate processes as a cross-check."""
import csv
from measure import locked, out

names = locked([out/"znver5-base-0","list"],capture_output=True,text=True).stdout.splitlines()
with (out/"isolated.tsv").open("w") as stream:
    writer = csv.writer(stream,delimiter="\t",lineterminator="\n")
    writer.writerow(["arch","pad","build","kernel","elements","reps","seconds","ns_per_element","digest"])
    for index,name in enumerate(names):
        for build in (("base","head") if index%2==0 else ("head","base")):
            result = locked([out/f"znver5-{build}-0",name,0],capture_output=True,text=True)
            row = result.stdout.split()
            assert len(row)==6 and row[0]==name
            writer.writerow(["znver5",0,build,*row])
            stream.flush()
