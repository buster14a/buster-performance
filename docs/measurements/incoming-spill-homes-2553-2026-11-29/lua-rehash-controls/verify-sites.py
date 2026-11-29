from pathlib import Path
from subprocess import check_output,run
import re,sys,hashlib
images=Path(sys.argv[1]); refs=Path(sys.argv[2]); scripts=Path(sys.argv[3])
for pad in [0,16,32,48]:
 source=images/f'lua-{pad}'; image=bytearray(source.read_bytes())
 text=check_output(['objdump','-dw','-Mintel','--disassemble=rehash',source],text=True)
 ins=[(int(m[1],16), bytes.fromhex(m[2]),m[3].strip()) for line in text.splitlines()
      if (m:=re.match(r'^\s*([0-9a-f]+):\s+((?:[a-f0-9]{2} )+)\s*(\S.*)$',line))]
 loads=[line.split('\t') for line in Path(f'{pad}-tables.sites').read_text().splitlines()]
 proof={int(l[2],16):int(l[3]) for l in loads if l[0]=='rehash' and l[3] in ['54','69']}
 assert len(proof)==2
 for addr,ordinal in proof.items():
  start=next(i for i,row in enumerate(ins) if row[0]==addr)
  assert ins[start][1]==bytes.fromhex('48 8b 94 24 88 00 00 00') and ins[start][2].split()==['mov','rdx,QWORD','PTR','[rsp+0x88]']
  kill='xor    edx,edx' if ordinal==54 else 'mov    edx,DWORD PTR [rsp+0xac]'
  for _,_,asm in ins[start+1:]:
   if asm==kill:break
   assert asm.split()[0] in ['mov','movzx','and','sub','shl'] and not re.search(r'\b(rdx|edx|dx|dl|dh)\b',asm),asm
  else:raise ValueError('missing overwrite')
  segs=[l.split() for l in check_output(['readelf','-lW',source],text=True).splitlines() if l.strip().startswith('LOAD')]
  offs=[int(s[1],16)+addr-int(s[2],16) for s in segs if 'E' in s and int(s[2],16)<=addr<int(s[2],16)+int(s[4],16)]
  off,=offs
  assert image[off:off+8]==ins[start][1]
  image[off:off+8]=bytes.fromhex('0f 1f 84 00 00 00 00 00')
 target=Path(f'trial-{pad}').resolve(); target.write_bytes(image); target.chmod(0o700)
 for load in ['arithmetic','calls','tables','strings','closures']:
  assert check_output([target,scripts/f'{load}.lua'])==(refs/f'{load}-clang0.out').read_bytes()
 print(pad,sorted(proof),hashlib.sha256(image).hexdigest(),'5 Lua checks passed')
