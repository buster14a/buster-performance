#!/usr/bin/env python3
"""Replay main's reverse search over the measured requests and check every returned row."""
from pathlib import Path
import argparse
import gzip

parser=argparse.ArgumentParser()
parser.add_argument("directory",type=Path)
parser.add_argument("--archive",type=Path)
args=parser.parse_args()
print("workload\trequests\tnamed_searches\tfile_rows\tbase_rows_examined\tindexed_slots_examined\tsmall_rows_examined\tfinal_slots\texhaustions")
archive=[]
for src in sorted(args.directory.glob("*.trace")):
    latest={}; names_count=0; backwards=slots=small=searches=physical=failed=capacity=0
    for s in src.read_text().splitlines():
        if not s.startswith("debug-file\t"):
            continue
        tag,search,rows,result,probes,short,room,bailed,name=s.split("\t",8)
        search,rows,result,probes,short,room,bailed=map(int,(search,rows,result,probes,short,room,bailed))
        assert rows==names_count,(src,rows,names_count)
        if search:
            searches+=1
            previous=latest.get(name)
            backwards+=rows if previous is None else rows-previous
        else:
            physical+=1; previous=None
        slots+=probes; small+=short; capacity=max(capacity,room)
        if bailed:
            assert rows==65535 and previous is None and result==0
            failed+=1
        elif previous is not None:
            assert result==previous,(src,name,result,previous)
        else:
            assert result==rows,(src,name,result,rows)
            latest[name]=rows; names_count+=1
        if args.archive:
            archive.append(f"{src.stem}\t"+s.removeprefix("debug-file\t"))
    print(src.stem,searches+physical,searches,names_count,backwards,slots,small,capacity,failed,sep="\t")
if args.archive:
    header="workload\tsearch\trows_before\treturned_index\tindexed_probes\tsmall_inspections\tslot_capacity\tbailed\tname\n"
    args.archive.write_bytes(gzip.compress((header+"\n".join(archive)+"\n").encode(),mtime=0))
