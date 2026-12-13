#!/usr/bin/env python3
# bucket.py SRCLINE-REPORT: perf report --sort srcline percentages summed by function line range (v3's sources).
import re, sys, collections
ranges = """foreign.c foreign_check_tables_vector 2533 2596
foreign.c foreign_check_tables 2459 2531
foreign.c foreign_store_bits 2870 2875
foreign.c foreign_headers_vector 2883 3376
foreign.c foreign_object_headers 3380 3432
foreign.c foreign_symbols_vector 3565 3866
foreign.c foreign_symbol_exact 3469 3518
foreign.c foreign_fill_symbols 3909 3947
foreign.c foreign_parse 4123 4236
foreign.c foreign_prefetch 2832 2865
foreign.c foreign_headers_exact 2632 2817
foreign.c foreign_class 3435 3456
foreign.c foreign_kind_bitcode 1171 1199
import.c import_elf_header 451 493
import.c import_elf_names 497 506
import.c import_section_name_rows_batch 1827 1910
import.c import_name_matches 1924 1988
import.c import_vector_symbol_table 2294 2340
import.c import_load_records3 1656 1687
import.c import_vector_symbol_sections 2344 2356
import.c import_section_header 418 423
import.c import_elf 510 528
import.c import_symbols 795 842
import.c import_section_name 531 543
lane.c arena 2300 2340
link.c link_hash_transpose 676 800"""
table = [(f, n, int(a), int(b)) for (f, n, a, b) in (l.split() for l in ranges.splitlines())]
sums = collections.Counter()
for line in open(sys.argv[1]):
    m = re.match(r"\s*([\d.]+)%\s+(\S+):(\d+)", line)
    if not m:
        continue
    pct, f, ln = float(m.group(1)), m.group(2), int(m.group(3))
    name = next((n for (tf, n, a, b) in table if tf == f and a <= ln <= b), f + ":other")
    sums[name] += pct
total = sum(sums.values())
for (name, pct) in sums.most_common(25):
    print(f"{pct:7.2f}%  {name}")
print(f"{total:7.2f}%  total")
