#!/usr/bin/env python3
# The daemon rows' table from results/{base,head}/*.json. usage: grow.py (in the record's directory)
import json
I=["hello_pie","hello_static","sqlite_o","sqlite_g","raddbg","synth_o","synth_g","buster_self","synthcpp_o","synthcpp_g"]
for mode in ("mt","1t"):
    print(f"\n**{'Default lanes' if mode=='mt' else 'One lane, CPU 2'}**, ms\n\n| Input | first growth: main | head | shrink back: main | head | alternating (#4610's row): main | head | equal size: main | head |\n| --- |"+" ---: |"*8)
    for i in I:
        m=[json.load(open(f"results/{a}/{i}.{mode}.json"))["metrics"] for a in("base","head")]
        c=[f"{x['buster_ldc:'+k]['median_ms']:.3f}" for k in("edit1_grow_first","edit1_shrink_after","edit1_grow","edit1_exact") for x in m]
        print(f"| {i} | "+" | ".join(c)+" |")
