from pathlib import Path
import csv, hashlib, re, subprocess, sys
root=Path(sys.argv[1])
out=csv.writer(sys.stdout, delimiter="\t", lineterminator="\n")
out.writerow(["unit","side","object_bytes","text_bytes","strings_bytes","debug_line_bytes","tape_units","units","sha256"])
for side,rev in [("main","a86d7d8aaef9a7c14763f084865cd48491c21cd7"),("combined",sys.argv[2] if len(sys.argv)>2 else "a3de6272bd4dbe6b74f4fbebb59814661fd5e72d")]:
    for name in ["sqlite","sqlite-debug","xxhash","lua"]:
        paths=sorted((root/f"lua-{rev}").glob("*.o")) if name=="lua" else [root/f"{name}-{rev}.o"]
        assert len(paths)==(33 if name=="lua" else 1)
        sizes={key:0 for key in [".text",".rodata.str1.1",".debug_line"]}
        obj_bytes=0
        tape=0
        hashes=[]
        for file in paths:
            rows=subprocess.check_output(["size","-A","-d",file],text=True).splitlines()
            for row in rows:
                parts=row.split()
                if len(parts)>=2 and parts[0] in sizes:
                    sizes[parts[0]]+=int(parts[1])
            obj_bytes+=file.stat().st_size
            comment=subprocess.check_output(["readelf","-p",".comment",file],text=True)
            tape+=int("buster tape" in comment)
            hashes.append(hashlib.sha256(file.read_bytes()).hexdigest())
        sha=hashes[0] if len(paths)==1 else hashlib.sha256((root/f"lua-{rev}.sha256").read_bytes()).hexdigest()
        out.writerow([name,side,obj_bytes,*sizes.values(),tape,len(paths),sha])
