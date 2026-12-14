import csv
import re
import subprocess
from pathlib import Path

root = Path(__file__).resolve().parent
obj = subprocess.check_output(['readelf','-sW',str(root/'profile.o')],text=True)
raw = subprocess.check_output(['readelf','-lW',str(root/'count-driver')],text=True)
load0 = min(int(r.split()[2],16) for r in raw.splitlines() if r.lstrip().startswith('LOAD '))
extent = {r[7]:(int(r[1],16),int(r[2])) for line in obj.splitlines() if len(r:=line.split()) >= 8 and r[3]=='FUNC' and r[6]!='UND'}
relocated = next(int(r.split()[0],16) for r in (root/'symbols.txt').read_text().splitlines() if r.endswith(' historical_tokenize')) - extent['historical_tokenize'][0]
ranges = [(relocated+start,relocated+start+size) for start,size in extent.values()]
with (root/'small-counts.tsv').open() as f:
    measured = {int(row['ip'],16):int(row['count']) for row in csv.DictReader(f,delimiter='\t')}
step = {}
for line in (root/'small-step.hist').read_text().splitlines():
    if line and not line.startswith('#'):
        off,n = line.split()
        pc=load0+int(off,16)
        if any(a<=pc<b for a,b in ranges): step[pc]=int(n)
assert measured==step
print(f'{len(step)} original instruction addresses, {sum(step.values())} retired instructions, identical counts')
