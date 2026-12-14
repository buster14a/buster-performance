"""Join retired-instruction samples to the original lexer unit's annotated machine code."""
import collections
import re
from pathlib import Path

root = Path(__file__).resolve().parent / "receipts"
instructions = {}
symbols = {}
for line in (root / "assembly.txt").read_text().splitlines():
    header = re.match(r"^[0-9a-f]+ <(.+)>:$", line)
    if header:
        function = header[1]
    row = re.match(r"^\s*([0-9a-f]+):\s+(\S+)(?:\s+(.*))?", line)
    if row:
        ip = int(row[1], 16)
        instructions[ip] = (row[2], (row[3] or "").split("#", 1)[0].strip())
        symbols[ip] = function

def classify(op, args):
    operands = [a.strip() for a in args.split(",")]
    frame = [re.search(r"\[(?:rsp|rbp)(?:\]|[+-])", a) is not None for a in operands]
    vector_move = re.match(r"^v?mov(?:dq|ap|up)", op)
    if op == "mov" and len(operands) == 2 and frame[0] and re.fullmatch(r"(?:-?0x[0-9a-f]+|-?\d+)", operands[1]):
        return "immediate store to stack"
    if op.startswith("kmov"):
        return "mask transfer"
    if op in {"call", "ret", "push", "pop", "leave"}:
        return "call, return or frame push/pop"
    if op.startswith("j"):
        return "branch"
    if op == "lea":
        return "address calculation"
    if vector_move and frame[0]:
        return "vector store to stack"
    if vector_move and any(frame[1:]):
        return "vector load from stack"
    if vector_move:
        return "other vector move"
    if op.startswith(("v", "k")):
        return "vector or mask computation"
    if any(frame):
        return "other stack access"
    return "other integer or memory operation"

periods = collections.Counter()
counts = collections.Counter()
by_symbol = collections.Counter()
ips = collections.Counter()
for line in (root / "samples.txt").read_text().splitlines():
    m = re.match(r"^\s*(\d+)\s+([0-9a-f]+)\s+(.*?)\s+\((.*)\)\s*$", line)
    assert m,line
    period, ip, symbol, dso = int(m[1]), int(m[2],16), m[3], m[4]
    if dso.endswith("/history-driver") and ip in instructions:
        category = classify(*instructions[ip])
        ips[ip] += 1
    else:
        category = "other image or unresolved"
    periods[category] += period
    counts[category] += 1
    by_symbol[symbol] += period
measured_bytes = 41529578 * 10
print("category\tsamples\testimated instructions/byte\tpercent")
for category, weight in periods.most_common():
    print(f"{category}\t{counts[category]}\t{weight/measured_bytes:.3f}\t{100*weight/sum(periods.values()):.2f}")
print(f"TOTAL\t{sum(counts.values())}\t{sum(periods.values())/measured_bytes:.3f}\t100.00")
with (root / "address-samples.tsv").open("w") as f:
    f.write("ip\tsamples\tsymbol\tassembly\n")
    for ip,n in sorted(ips.items()):
        f.write(f"{ip:x}\t{n}\t{symbols[ip]}\t{' '.join(instructions[ip])}\n")
