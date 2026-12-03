from pathlib import Path
import hashlib,subprocess,sys
p=Path(sys.argv[1])
print("source\tmode\tmain_elf_bytes\tcombined_elf_bytes\tmain_text_bytes\tcombined_text_bytes\tmain_sha256\tcombined_sha256")
for src in sorted((p/'base').glob('*.o')):
    end=p/'head'/src.name
    def inspect(f):
        header=subprocess.check_output(['readelf','-p','.comment',f],text=True)
        mode='tape' if 'buster tape' in header else 'fallback'
        size=int(next(r.split()[1] for r in subprocess.check_output(['size','-A','-d',f],text=True).splitlines() if r.startswith('.text ')))
        return mode,f.stat().st_size,size,hashlib.sha256(f.read_bytes()).hexdigest()
    a=inspect(src); b=inspect(end); assert a[0]==b[0]
    print(src.stem,a[0],a[1],b[1],a[2],b[2],a[3],b[3],sep='\t')
