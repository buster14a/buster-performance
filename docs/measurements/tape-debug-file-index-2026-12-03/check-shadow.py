import re,sys
from pathlib import Path
s=Path(sys.argv[1]).read_text()
names={int(i):n for i,n in re.findall(r'file_names\[\s*(\d+)\]:\s+name: "([^"]*)"',s)}
same=[i for i,n in names.items() if n=="shadow-headers/shadow.h"]
assert len(same)==2
pairs=[(int(line),int(file)) for line,file in re.findall(r'^0x[0-9a-f]+\s+(\d+)\s+\d+\s+(\d+)\s',s,re.M)]
assert set(pairs)=={(40,same[0]),(1,same[1]),(70,same[1]),(90,same[1])},pairs
print("physical duplicate and newest-row lookups verified across growth")
