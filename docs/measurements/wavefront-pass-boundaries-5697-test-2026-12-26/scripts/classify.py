"""Conservative source classification on the *stock* binary only.
Offsets are from nm symbols, after checking the cmp/test preceding each
branch and the debug locations. Mark mixed or unchecked sites 'other'.
Recheck these offsets after changing code, compiler, or flags.
"""
from collections import Counter
import csv
from pathlib import Path

root = Path(__file__).resolve().parents[1] / 'out'
sites = list(csv.DictReader((root/'ibs.tsv').open(), delimiter='\t'))
# Offsets are the reported RIP from the start of the named symbol.
# On fused branches IBS can identify the immediately preceding test.
# Classify that address directly. Both cmp and jcc can be present at
# a site (e.g. match_call +157/+15a). Each sample contributes once.
# Credit only predicates of opcode, width, immediate fit and direct
# operand opcodes/fit. Leave deeper operands and mixed checks in other.
key = {
    "match": "4c6 661 749 90b a84 b84 e6d 1412 148c 1622",
    "match_alu": "60 70 7a 7e 89 13b 13f 14e 161 184 196 258 301 5e1",
    "match_call": "21",
    "match_rare": "48 9b b1 1f7 1fb 289 28b 39e 402 913 91c 926 9cd c13",
}
# Loop control, liveness, previous folds, use counts, block and barrier checks.
state = {
    "match": ("1b3 1c9 28c 33a 389 38c 3f9 4e7 563 689 753 a08 a8e a9e "
              "109a 1105 1684 176a 176d 1815 184e"),
    "match_alu": "1df 272 31f 5f2 5fd",
    "match_addr_slow": "64 2ad 2bc",
    "try_match_rmw": "81",
    "match_call": "9b 157 15a",
}


def category(symbol, off):
    if symbol == "match" and off in ("43c", "449"):
        return "dispatch"
    if off in key.get(symbol, "").split():
        return "other_key"
    if off in state.get(symbol, "").split() or symbol == "no_bar_between_wide":
        return "state_or_loop"
    return "other"


hits = Counter()
for row in sites:
    sym = row["symbol"].removeprefix("wf_b2_soa_")
    if sym.startswith("match") or sym in ("can_fold_load", "try_match_rmw", "no_bar_between_wide"):
        off = row["offset"].removeprefix("0x")
        bucket = category(sym, off)
        if bucket == "dispatch":
            assert row["source"].endswith("soa.c:2541")
        hits[sym, off, row["op"], row["source"], bucket, row["pad"]] += int(row["samples"])

pads = ("0", "512", "1024")
cats = ("dispatch", "other_key", "state_or_loop", "other")
table = {}
for k in sorted({k[:-1] for k in hits}):
    table[k] = [hits[*k, pad] for pad in pads]
with open(root/'sites.tsv', 'w') as f:
    print("symbol", "offset", "op", "source", "category", *pads, "samples", sep="\t", file=f)
    for k, v in sorted(table.items(), key=lambda item: -sum(item[1])):
        print(*k, *v, sum(v), sep="\t", file=f)
with open(root/'shares.tsv', 'w') as f:
    print("pad", "scope", *cats, "total", "key_pct", "unclassified_pct", sep="\t", file=f)
    for pad in (*pads, "pooled"):
        for scope in ("match", "K-Match"):
            n = Counter()
            for (sym, off, op, src, cat, which), count in hits.items():
                if (scope == "K-Match" or sym == scope) and (pad == "pooled" or pad == which):
                    n[cat] += count
            total = sum(n.values())
            print(pad, scope, *(n[c] for c in cats), total, round(100*(n[cats[0]]+n[cats[1]])/total, 2),
                  round(100*n["other"]/total, 2), sep="\t", file=f)
print((root/'shares.tsv').read_text())
