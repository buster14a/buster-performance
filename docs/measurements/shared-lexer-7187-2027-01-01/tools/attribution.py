# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
"""Fold original PC counts by underlying C function, preserving all hits."""
import bisect, collections, re
from pathlib import Path

ARMS = ("opt","embed2","lazy","twin","lean","order","packed","paired")

def canon(symbol):
    # Optimizer-only static functions carry Itanium internal linkage and a Clang suffix.
    m = re.match(r'^_ZL(\d+)(.*)$',symbol)
    if m:
        symbol = m[2][:int(m[1])]
    return symbol

def load_arms(root, arms, binary):
    totals,entries = {},{}
    counts = iter((root/"counts.txt").read_text().splitlines())
    for arm in arms:
        bins = root/(arm+".ranges")
        names = {}
        for line in bins.read_text().splitlines():
            pc,n,name = line.split()
            pc,n = int(pc,16),int(n)
            assert pc not in names and n>0
            names[pc]=(n,canon(name))
        starts=sorted(names)
        assert all(a+names[a][0]<=b for a,b in zip(starts,starts[1:]))
        totals[arm] = collections.Counter()
        entries[arm] = collections.Counter()
        last = -1
        visited = set()
        pcs=0
        with (root/f"raw/{arm}.pcs").open() as f:
            for line in f:
                pc,num=line.split()
                pc,num=int(pc,16),int(num)
                assert last<pc and num>0
                last=pc
                pcs+=1
                idx=bisect.bisect_right(starts,pc)-1
                assert idx>=0
                start=starts[idx]
                visited.add(start)
                size,name=names[start]
                assert pc<start+size
                totals[arm][name]+=num
                if pc==start:
                    entries[arm][name]+=num
        assert len(visited)==len(names)
        assert next(counts)==f"{arm} {binary(arm,'2112')} 220/220 pre and post"
        assert next(counts)==f"{pcs} PCs {sum(totals[arm].values())} hits"
    assert next(counts,None) is None
    return totals,entries

def compute(table, binary):
    totals,entries = load_arms(Path("trace"),ARMS,binary)
    front = ("opt","embed2","packed")
    early,early_entries = load_arms(Path("trace/front"),front,binary)
    rows=[]
    for arm in front:
        for name in sorted(set(totals[arm]) | set(early[arm])):
            rows.append((arm,name,totals[arm][name],early[arm][name],early[arm][name]-totals[arm][name],
                         entries[arm][name],early_entries[arm][name]))
        assert entries[arm]["wf_cc_opt_takes_operand_cold"] == (0 if arm=="opt" else 222)
        assert not early_entries[arm]["wf_cc_opt_takes_operand_cold"]
        assert entries[arm]["wf_lex_tile"] == early_entries[arm]["wf_lex_tile"] == 551
    table("routing","arm function last first first_minus_last entries_last entries_first",rows)
    print("Moving --wf-opt to argv[1], change in hits",[(a,sum(early[a].values())-sum(totals[a].values())) for a in front])
    symbols = sorted(set().union(*totals.values()))
    for key,source in (("trace-functions",totals),("trace-entries",entries)):
        data=[]
        for name in symbols:
            numbers=[source[arm][name] for arm in ARMS]
            data.append((name,*numbers,numbers[1]-numbers[0],numbers[4]-numbers[3],numbers[5]-numbers[4],numbers[6]-numbers[0],numbers[6]-numbers[7]))
        table(key,"function "+" ".join(ARMS)+" embed_minus_opt lean_minus_twin order_minus_lean packed_minus_opt packed_minus_paired",data)
    print("Batched ctest220 original PC hits",[(a,sum(totals[a].values())) for a in ARMS])
    return totals
