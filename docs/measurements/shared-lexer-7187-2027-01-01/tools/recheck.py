#!/usr/bin/env python3
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Adapted from the #7195 verifier (buster-performance aa5ca94d29, tools/recheck.py).
# Run at the restored #7187 record root. All time estimates are recomputed from raw samples.
from pathlib import Path
import collections, csv, datetime, hashlib, json, math, re, shlex, statistics, sys
from reference.wf_count_aggregate import verify_and_load, parse_manifest
from reference.build_sweeps_index import verify_sweep_dir, ALL8, PADS
from wf_c_analyze import parse_and_validate_both_orders_raw, verify_printed_ci_text

if not __debug__:
    raise RuntimeError("Run without -O")
if len(sys.argv) != 2:
    raise SystemExit("usage: python3 -B tools/recheck.py FRESH_OUTPUT")
out = Path(sys.argv[1])
out.mkdir(parents=True)
checks = Path("checks")
build = Path("build")
small = Path("small")
epoch = "1700000000"
cpu = "AMD Ryzen 7 9700X 8-Core Processor"
tools = Path("tools")

def sha(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()

def digests(path):
    return {f:h for h,f in (ln.split() for ln in path.read_text().splitlines())}

def rows(path):
    with path.open() as f:
        return list(csv.DictReader(f, delimiter="\t"))

def table(name, titles, data):
    with (out / (name + ".tsv")).open("w") as f:
        w = csv.writer(f, delimiter="\t", lineterminator="\n")
        w.writerow(titles.split())
        for row in data:
            assert len(row) == len(titles.split()), (name, row)
            w.writerow(row)

def hold(label):
    text = (Path("holds") / (label + ".log")).read_text()
    assert text.endswith("exit=0\n") and cpu in text and "command: " in text
    dates = re.findall(r"^20[0-9-]+T[0-9:]+,[0-9]{9}\+00:00$", text, re.M)
    assert len(dates) == 2, label
    interval = datetime.datetime.fromisoformat(dates[1]) - datetime.datetime.fromisoformat(dates[0])
    assert 0 < interval.total_seconds() < 111, label
    return text, dates, interval.total_seconds()

known = digests(build / "control-binaries.sha256")
for ref in ("cc","opt","A6","embed"):
    piece = digests(build / "controls7195" / (ref + ".sha256"))
    assert len(piece) == 8 and all(known[p] == h for p,h in piece.items())
for name in ("lazy","first","eager","full","placed","lean","order","packed","twin","pool","paired","seat","shifted"):
    known.update(digests(build / (name + ".sha256")))
def binary(name, p):
    return known[f"{name.removesuffix('_dup')}/p{p}/buster-cc"]
assert binary("embed",0) == binary("embed2",0)
assert binary("cc",0) != binary("base",0)
assert digests(build/"eager-objects.sha256")["eager/p0/optimizer.o"] == digests(build/"lazy-objects.sha256")["lazy/p0/optimizer.o"]
timers = digests(build/"tools.sha256")
tiny_tools = digests(build/"tiny-tools-v1.sha256")
assert tiny_tools["tools/stock"] == timers["tools/stock"]
assert "PASS" in (checks/"abi-final.txt").read_text()
assert len(digests(checks/"gate-source.sha256"))==18
assert sha(checks/"work-reference.tsv")=="84697f6c0916fa39fafcfeef6f0b0d8182067fb7577fc1d1f74fea41bc3c58c1"
assert (checks/"inputs.sha256").read_text().split()[0]=="9a0df3ff7959a3314ffd50fc787e64c09e7ec53aa7c7d8e929f804d28ff7140f"
assert len(rows(checks/"seat-instructions.tsv"))==6
for p in PADS:
    assert re.search(rf"^pad {p} mask load 0x[0-9a-f]+ at 0x423394 table load 0x[0-9a-f]+ at 0x410880$",(checks/"fault-origin.txt").read_text(),re.M)
assert (checks/"owner.types").read_bytes() == (checks/"user.types").read_bytes()
assert (checks/"owner.engine").read_bytes() == (checks/"user.engine").read_bytes()
common = [l for l in (checks/"owner.engine").read_text().splitlines() if l.split()[-1] not in
          "opt b1_refused b1_error jumps_stored jumps_repeat jumps_unavailable_whole jumps_repeats_known".split()]
assert common == (checks/"cc.engine").read_text().splitlines()
special = [l.split() for l in (checks/"refs.tsv").read_text().splitlines()]
assert len(set(s[0] for s in special)) == len(special) == 1428
assert all(a==b and min(int(m),int(n)) > 0 for a,m,b,n in special)
assert len((checks/"closure").read_text().splitlines())==504
assert set(s[0] for s in special).isdisjoint((checks/"closure").read_text().splitlines())
print("ABI and specialization",len(common)-1,"common field entries,",len(special),"functions addressing the fixed front")

for name in ("embed2","full","placed","lean","order","packed","paired"):
    data = [l.split("\t") for l in (checks/f"{name}-entry.tsv").read_text().splitlines()]
    pads = PADS[:2] if name == "embed2" else PADS
    assert len(data) == 2*len(pads)
    for i, p in enumerate(pads):
        a,b = data[2*i:2*i+2]
        assert a[:3] == [name,p,"0"] and b[:3] == [name,p,"2"]
        for address in (3,4):
            assert (a[address] == b[address]) == (name not in ("embed2","paired"))
        assert a[5]!=b[5] and a[6]!=b[6] and a[8]!=b[8]
        assert a[9]=="plain" and b[9]=="optimized" and a[10]!=b[10]
    if name=="paired":
        probe=(checks/"pair-proof.log").read_text()
        assert probe.splitlines()[:5]==["paired","wf_cc_start_glibc","wf_libc_late","wf_libc_late_environment","723 matched training functions"]
        assert "695 matched training functions" in probe
        routes=(checks/"paired-routes.tsv").read_text().splitlines()
        assert len(routes)==265 and routes[-1]=="PASS"
        assert all(r.split("\t")[1]=="buster-cc" for r in routes[:-1])
        fixed=digests(build/"packed-objects.sha256")
        control=digests(build/"paired-objects.sha256")
        for p in PADS:
            obj=f"packed/p{p}/cc.o"
            assert fixed[obj]==control[obj]
            assert f"p{p} "+binary("paired",p) in probe
        for f,h in digests(build/"paired-profile.sha256").items():assert sha(build/f)==h
        for i,p in enumerate(PADS):
            base=probe.split(f"p{p} "+binary("paired",p)+"\n")[1].splitlines()
            assert int(base[0].split()[0],16)==int(data[2*i][4],16)
            assert int(base[3].split()[0],16)==int(data[2*i+1][4],16)
            assert int(base[4].split()[0],16)==int(data[2*i+1][3],16)
            assert all("_ZL11wf_lex_tileP" in l for l in base[5:7])
        print("Matched placement control, same 8 plain objects, distinct private lexer at every pad")
    elif name!="embed2":
        symbols = (checks/f"{name}-symbols.txt").read_text()
        assert symbols.count("lexer symbols 26\n")==8 and symbols.count("from wf_lex_tile\n")==8
        routes = (checks/f"{name}-routes.tsv").read_text().splitlines()
        assert routes[-1]=="PASS" and len(routes)==298
        assert {tuple(l.split("\t")[:2]) for l in routes[:-1]} == {(p,"buster-cc") for p in PADS} | {("0","ordinary")}
        for p in PADS:
            assert binary(name,p) in symbols
        print("single lexer",name,"8 pads, both entries,",len(routes)-1,"probe rows")

assert binary("shifted",0)==binary("seat",0)
assert set(digests(build/"pads.sha256"))=={f"base/p{p}/pad.o" for p in PADS}
assert (build/"table-reproduction.log").read_text().endswith("PASS. One-core replay verified all eight load images and the recorded address fields.\n")
assert all(f"shifted/p{p}/buster-cc: OK" in (build/"table-reproduction.log").read_text() for p in PADS)
aligned=rows(checks/"position-proof.tsv")
assert len(aligned)==48 and {r["pad"] for r in aligned}==set(PADS)
frames=digests(build/"shifted-objects.sha256")
for p in PADS:
    f=f"packed/p{p}/cc.o"
    assert frames[f]==digests(build/"packed-objects.sha256")[f]
    changed=[r for r in aligned if r["pad"]==p]
    assert len(changed)==6 and sum(r["address_kind"]=="rip" for r in changed)==1
    assert {r["code"] for r in changed}=={"6271fd486fa0","6271fd486fa2","6271fd486fa6","0fb687","0fb688","6271fd486f0d"}
    assert all(0x540000<=int(r["pc"],16)<0xa09150 for r in changed)
    assert {r["original"] for r in changed}=={"0x410880","0x4203c0"}
    assert all(r["probe"]==("0x410880" if r["original"]=="0x4203c0" else "0x4203c0") for r in changed)
assert (checks/"shifted-entry.tsv").read_text().replace("shifted\t","packed\t")== (checks/"packed-entry.tsv").read_text()
print("Position probe matches the original addresses and outputs, six changed operands at each pad")

sizes={r["arm"]:r for r in rows(checks/"sizes.tsv")}
assert len(sizes)==18
for arm,r in sizes.items():
    assert r["sha256"]==binary(arm,0) and r["below_end"]==r["front_start"]
    assert int(r["exec_sum"])>int(r["text"])>0
    assert int(r["cores"])==(2 if arm in ("embed","embed2","eager","lazy","twin","paired") else 1)
assert int(sizes["packed"]["text"])-int(sizes["paired"]["text"])==-166080
assert int(sizes["packed"]["dormant_ro"])-int(sizes["paired"]["dormant_ro"])==-30168
assert int(sizes["lean"]["text"])-int(sizes["twin"]["text"])==-165184
assert int(sizes["lean"]["dormant_ro"])-int(sizes["twin"]["dormant_ro"])==-30176
assert int(sizes["pool"]["file"])-int(sizes["packed"]["file"])==-65616
assert int(sizes["packed"]["file"])-int(sizes["embed"]["file"])==-215536
assert "Walk sources and driver flag file match the original" in (build/"chain.log").read_text()
for p in PADS:assert f"paired/p{p}/buster-cc: OK" in (build/"rebuilt-controls.log").read_text()
assert "seat/p0/buster-cc: OK" in (build/"rebuilt-controls.log").read_text()
assert (build/"reproduction.log").read_text().count("packed/p0/buster-cc: OK")==2
assert all(f"packed/p{p}/buster-cc: OK" in (build/"reproduction.log").read_text() for p in PADS)
assert (checks/"mode-probes.txt").read_text().count("observed=reject expected=reject")==3
assert (checks/"guards.log").read_text().count("error:")==3
reject=(checks/"reject-first.txt").read_text()
assert "first "+binary("first",0)+" status 1" in reject and "'spmd.h' file not found" in reject
assert "packed "+binary("packed",0)+" status 0" in reject
orig=rows(checks/"front.tsv")
assert len(orig)==1428 and all(int(r["cc"])>0 and r["cc"]==r["base"]==r["embed"] and int(r["packed"])>0 for r in orig)
assert {r["function"] for r in orig if r["cc"]!=r["packed"]}=={"wf_lower_local_decl_loop_cold"}
assert sum(int(r["cc"]) for r in orig)==20041 and sum(int(r["packed"]) for r in orig)==20044
assert {tuple((r["function"],r["embed"],r["function"],r["packed"])) for r in orig}==set(map(tuple,special))
cg=rows(checks/"review/codegen.tsv")
assert len(cg)==24 and sum(int(r["sign_calls"]) for r in cg if r["arm"]=="full")==6
assert all(r["mask_calls"]==r["sign_calls"]==r["other_leaf_calls"]==r["stack_zmm0_ops"]=="0" for r in cg if r["arm"] in ("lean","packed"))
for k in ("packed","crt","san","final-original","final-paste-control"):
    assert (checks/f"review/batch-{k}.log").read_text().endswith("PASS\n")
assert "1166 checks, 0 failures" in (checks/"review/policy.log").read_text()
assert "SELF-TEST OVERALL: PASS" in (checks/"review/count-regular.log").read_text()
print("Reproduced 8 binaries and alternate CRT, 20041 -> 20044 direct relocations, 2 -> 1 tile cores")

ir = (checks/"ir-owners.txt").read_text().splitlines()
assert ir[-1]=="PASS"
defs = [l.split("\t") for l in ir[6:-1]]
assert len({d[2] for d in defs})==len(defs)==210
assert sum(d[0]=="lex.c" and d[-2:]==["1","0"] for d in defs)==194
assert sum(d[0]=="lex_leaf.h" and d[-2:]==["1","1"] for d in defs)==16
linked=rows(checks/"linked-lexer.tsv")
assert len(linked)==len(defs)
assert {(r["source"],r["function"]) for r in linked}=={(d[0],d[2]) for d in defs}
for r in linked:
    assert r["user"]=="0" and r["owner"] in ("0","1")
    assert r["source"]!="lex_leaf.h" or r["owner"]=="0"
    assert all(r["p"+p]==r["owner"] for p in PADS)
assert sum(int(r["owner"]) for r in linked)==132
print("Linked definitions 132 named lexer functions, no out-of-line header helpers, all eight pads")
for name in ("wf_lex_tile","wf_lex_tile_core","wf_handle_directive","wf_warp_inactive_if"):
    assert any(d[2]==name and d[0]=="lex.c" for d in defs)
    assert any(r["function"]==name and r["owner"]=="1" and r["embed2"]=="2" for r in linked)
for name in ("lean","packed"):
    symbols=(checks/f"{name}-symbols.txt").read_text()
    assert "exported 56 imported 56 after dead-code removal" in symbols
    assert symbols.count(".lexer_ro ")==8 and symbols.count(".dormant_ro ")==8
    for p in PADS:
        chunk=symbols.split(f"pad {p} {binary(name,p)} bytes ")[1].split("\npad ")[0]
        for function in ("wf_lower_tile","wf_build_elf","wf_lower_function_body_fast","wf_eval_expr","wf_encode_flush"):
            assert re.search(rf"{function} fixed references=[1-9]",chunk)
gates=[]
for part in ("build","san","self","others"):
    log=(checks/f"gates/{part}.log").read_text()
    assert log.count("WAVEFRONT GATES: ALL PASS")==1
    gates+=re.findall(r"^==> GATE \[([^\]]+)\]: PASS",log,re.M)
assert len(gates)==len(set(gates))==16
assert "sibling dispatch: 2 execve, output and messages equal" in (checks/"standalone.log").read_text()
assert (checks/"review/ub-compare.log").read_text().count("in wf_pp_exec_paste_bc_cold")==5
def modules(side):
    f=checks/f"review/modules-{side}.log"
    return sorted(re.sub(r"^([^:]+):[0-9]+:", r"\1:",line) for line in f.read_text().splitlines() if not line.startswith("modules:"))
assert modules("base")==modules("revised") and len(modules("base"))==34
print("IR ownership 194 lex.c definitions in owner only, 16 inline leaves in each input, 16 gates, 34 baseline module findings")

sanitizers = {"matrix-asan-lean":"lean-san/trial","matrix-asan-fixed":"lean-fixed/trial",
              "matrix-final-original":"local/asan-final-original/trial","matrix-final-paste-control":"local/asan-final-paste-control/trial"}
fault_cases = {"matrix-asan-lean","matrix-final-original"}
strict = (checks/"review/strict-ubsan.log").read_text()
assert strict.count("src/buster/compiler/pp.c:22013:58: runtime error:")==12
assert strict.count("in wf_pp_exec_paste_bc_cold")==6
strict_hashes=digests(checks/"review/strict-sanitizers.sha256")
for key in ("lean-results","packed-results","paired-results",*sanitizers):
    d = checks/"matrix"/key
    errors = 0
    count = 0
    for route in ("plain","opt0","opt2"):
        meta=json.loads((d/route/"meta.json").read_text())
        assert meta["cc_sha256"]==binary("cc" if route=="plain" else "opt",0)
        if key in sanitizers:
            if route=="plain":
                assert meta["opt_sha256"]==strict_hashes[sanitizers[key]]
            else:
                assert sanitizers[key] in (d/"as-opt").read_text()
        if key.endswith("-results"):
            target = key.split("-")[0]
            if route=="plain":
                assert meta["opt_sha256"]==binary(target,0)
            else:
                assert f"/{target}/p0/buster-cc" in (d/"as-opt").read_text()
                assert meta["opt_flag"] == "-O"+route[-1]
        log=(d/(route+".log")).read_text()
        assert "CONTROLS OVERALL: PASS (19/19)" in log
        for mode in ("no_w","with_w"):
            tab=rows(d/route/f"results_{mode}.tsv")
            assert len(tab)==len({r["id"] for r in tab})==424
            assert sum(r["cc_rc"]=="0" for r in tab)==401
            for r in tab:
                count += 1
                assert r["mode"]==mode and r["harness_error"]=="False"
                if key in fault_cases and r["id"]=="libpng__pngrutil_c":
                    assert r["cc_rc"]=="0" and r["opt_rc"]=="1" and r["exact_match"]=="False"
                    assert f"{key} {route} {mode} libpng__pngrutil_c {r['opt_stderr_sha256']}" in strict
                    errors += 1
                    continue
                assert r["exact_match"]=="True" and r["cc_rc"] in ("0","1")
                assert r["cc_obj_exists"]==str(1-int(r["cc_rc"]))
                for c in ("rc","obj_exists","obj_size","obj_sha256","stdout_sha256","stderr_sha256"):
                    assert r["cc_"+c]==r["opt_"+c]
    assert errors == (6 if key in fault_cases else 0)
    print("matrix",key,count-errors,"of",count,"matched, known UBSan rows",errors)
runtime=[s.split("\t") for s in (checks/"runtime.tsv").read_text().splitlines()]
assert len(runtime)==592 and {x[0] for x in runtime}=={"lean","packed"}
assert len({(x[0],x[1],x[2]) for x in runtime})==592
assert len({tuple(x[2:]) for x in runtime})==37
assert all(x[1] in PADS and int(x[3])>0 for x in runtime)
print("runtime objects",len(runtime),"exact comparisons")

def native_check(arm,level):
    ref = "opt" if level == "2" else "cc"
    root = checks/"native"
    baseline=(root/f"{ref}-O{level}-p0.tsv").read_bytes()
    lines=baseline.decode().splitlines()
    assert len(lines)==9 and f"extra=-O{level} SOURCE_DATE_EPOCH={epoch}" in lines[0]
    assert {l.split("\t")[0] for l in lines[1:]} == set(ALL8)
    expected=0
    for line in lines[1:]:
        cols=line.split("\t")
        assert len(cols)==11 and cols[1:3]==["OK","rc=0"]
        n=int(cols[5].split("=")[1])
        assert n==int(cols[6].split("=")[1]) and int(cols[7].split("=")[1])>0
        expected+=n
    assert expected==1594
    places=(checks/f"{arm}-O{level}.places").read_text()
    assert f"check-placements: PASS (8 binaries, {10 if level=='2' else 7}/" in places
    assert "8 distinct addr & 0xfff" in places and "distinct addr & 0x3f = 4" in places
    for p in PADS:
        assert (root/f"{arm}-O{level}-p{p}.tsv").read_bytes()==baseline
        assert binary(arm,p) in places

def pmu_stack(info,arms):
    # Reconstruct the controller's common argv/envp target. The measured absolute stage had 49 bytes.
    args=info["args"].replace("<STAGE>","/"+"x"*48).split()
    env=["PATH=/usr/bin:/bin","LC_ALL=C","SOURCE_DATE_EPOCH="+epoch]
    unpadded=[]
    for i,(_,prefix,_,_) in enumerate(arms):
        exe=f"/dev/shm/wf_cnt_XXXXXX/c0/a{i:02d}"
        output=f"/dev/shm/wf_cnt_XXXXXX/out/o{i:02d}.o"
        argv=[exe]+(["--wf-opt"] if prefix=="opt" else [])+args+["-o",output]
        words=argv+env
        unpadded.append((len(words),sum(len(w.encode())+1 for w in [exe]+words)))
    pointers=max(p for p,b in unpadded)+1
    length=max(b for p,b in unpadded)+64
    for p,b in unpadded:
        assert pointers-p in (1,2) and length-b>=20*(pointers-p)
    return f"{pointers}/{length}"

def granted_args(text):
    command,=[l for l in text.splitlines() if l.startswith("command: ")]
    return shlex.split(command[9:])

def counters():
    results=[]
    jobs=slots_n=l2=0
    for d in sorted(Path("counters").iterdir()):
        if not d.is_dir():continue
        groups=["G1"] if d.name.startswith(("layout","lean","seat")) else ["G1","G2","G3","G4"]
        assert len(list(d.glob("*.manifest")))==3
        assert len(list(d.glob("raw-slots-*.tsv")))==2*len(groups)+1
        for m in sorted(d.glob("*.manifest")):
            info=parse_manifest(m)
            assert info["series"]==d.name and info["workload"]==m.stem
            assert (info["K"],info["M"],info["copies"])==(4,8,4)
            assert info["args"].startswith("-O"+d.name[-1]+" ")
            assert len(set(info["arm_obj_sha"].values()))==1
            arms=[]
            for line in m.read_text().splitlines():
                if line.startswith("arm\t"):
                    _,name,prefix,prog,h,obj=line.split("\t")
                    assert h==binary(name,0) and prog.endswith(f"/bins/{name.removesuffix('_dup')}/p0/buster-cc")
                    assert prefix==("opt" if d.name.endswith("2") and name!="opt" else "no")
                    arms.append((name,prefix,h,obj))
            assert len(arms)==4 and len(set(a[0] for a in arms))==4
            for group in (["G1"] if m.stem=="tiny" else groups):
                suffix=f"{d.name}-{m.stem}-{group}-c0-8"
                t=d/f"raw-slots-{suffix}.tsv"
                meta=d/f"run-meta-{suffix}.txt"
                mt=meta.read_text()
                stack=pmu_stack(info,arms)
                assert "out_state=existing" in m.read_text().splitlines()
                expected=f"schedule K=4 M=8 cycle_slice=[0,+8) expected_slots=128 out_state=existing stack={stack}"
                assert expected in mt.splitlines(),(suffix,expected)
                assert "cpu_sibling=cpu=2 siblings=2 exclusive_owner=codex-7187-lexer" in mt
                assert "public_manifest_sha256="+sha(m) in mt and "registry_sha256="+sha(d/"arms.tsv") in mt
                for name,prefix,h,obj in arms:
                    assert f"name={name} prefix={prefix} bin_sha={h} obj_sha={obj}" in mt
                hold(f"pmu-{d.name}-{m.stem}-{group}")
                ok,errors,slots,events=verify_and_load(info,[t],[meta],group)
                assert ok and len(slots)==128,errors
                jobs+=1
                lines=iter((d/f"raw-perf-{suffix}.jsonl").read_text().splitlines())
                for slot in slots:
                    header=next(lines)
                    assert header.startswith("# slot ") and header.endswith(" perf_status=0")
                    for k in ("cycle","rot","round","pos","copy","arm"):
                        assert f" {k}={slot[k]} " in header
                    for event in events:
                        j=json.loads(next(lines))
                        assert j["event"]==event and float(j["counter-value"])==slot["vals"][event]
                        assert 99.5<=j["pcnt-running"]<=100 and j["event-runtime"]>0
                    slots_n+=1
                    if group=="G3":l2+=1
                assert next(lines,None) is None
                for a in info["arms"]:
                    metrics=events+(["cycles_total"] if group=="G1" else [])
                    for metric in metrics:
                        values=[s["vals"][metric] for s in slots if s["arm"]==a]
                        assert len(values)==32
                        q=statistics.quantiles(values,n=4,method="inclusive")
                        results.append((d.name,m.stem,group,a,metric,len(values),q[0],statistics.median(values),q[2]))
    table("counts","series workload group arm metric samples p25 median p75",results)
    assert (jobs,slots_n,l2)==(108,13824,2560)
    print("PMU",jobs,"jobs,",slots_n,"slots,",l2,"balanced L2 slots")
counters()

def per_token():
    known_work={r["project"]:int(r["pp"]) for r in rows(checks/"work-reference.tsv")}
    assert known_work=={"sqlite3":689270,"shell":199255}
    measured=collections.defaultdict(dict)
    for r in rows(out/"counts.tsv"):
        if r["series"] in ("packed0","packed2","match0","match2") and r["workload"] in known_work:
            key=(r["series"],r["workload"],r["arm"])
            measured[key][r["group"],r["metric"]]=float(r["median"])
    derived=[]
    for (series,name,arm),c in sorted(measured.items()):
        n=known_work[name]
        instr=c["G1","instructions:u"]
        user=c["G1","cycles:u"]
        kernel=c["G1","cycles:k"]
        total=c["G1","cycles_total"]
        miss=c["G1","ex_ret_brn_misp:u"]
        ic=c["G2","ic_tag_hit_miss.instruction_cache_miss:u"]
        op=c["G2","op_cache_hit_miss.op_cache_miss:u"]
        l2=c["G3","l2_cache_req_stat.dc_access_in_l2:u"]
        hit=c["G3","l2_cache_req_stat.dc_hit_in_l2:u"]
        ops=c["G4","ex_ret_ops:u"]
        derived.append((series,name,arm,n,instr/n,miss/n,instr/user,user,kernel,total,total*.01/n,
                        ops,ops/8,ops/(8*n),25.6*miss/n,35*miss/n,ic,op,l2,hit,c["G1","page-faults"]))
    assert len(derived)==32
    table("cost","series workload arm prior_pp insn_per_pp bmiss_per_pp ipc user kernel whole one_pct_per_pp ops retire_floor retire_floor_per_pp bmiss_low_per_pp bmiss_high_per_pp l1i_miss op_cache_miss l2dc_req l2dc_hit faults",derived)
per_token()

def ctest_counts():
    events = {
        "G1": ["cycles:u","cycles:k","instructions:u","ex_ret_brn:u","ex_ret_brn_misp:u","page-faults","minor-faults"],
        "G2": ["ic_tag_hit_miss.instruction_cache_miss:u","ic_cache_fill_l2:u","ic_cache_fill_sys:u",
               "op_cache_hit_miss.op_cache_miss:u","op_cache_hit_miss.all_op_cache_accesses:u"],
    }
    outrows = []
    slots = 0
    same = digests(build/"twin-objects.sha256")
    src = digests(build/"lean-objects.sha256")
    ref = Path("ctest/p0-G1/reference.sha256")
    assert set(digests(ref)) == {f"{i:05d}.o" for i in range(1,221)}
    for pad,key in (("0",""),("2112",""),("2112","argv-"),("0","match-"),("2112","match-")):
        diagnostic=key=="argv-"
        obj = f"lean/p{pad}/cc.o"
        assert same[obj] == src[obj]
        assert (checks/f"native/twin-O2-p{pad}.tsv").read_bytes() == (checks/"native/opt-O2-p0.tsv").read_bytes()
        arms = ["opt","embed2"] + (["eager"] if pad=="0" else []) + ["lazy","twin","lean","order","packed"]
        if diagnostic:
            arms = ["opt","embed2","lean","packed","opt_first","embed2_first","lean_first","packed_first"]
        if key=="match-":
            arms = ["opt","embed2","lazy","twin","lean","order","paired","packed"]
        k = len(arms)
        for group,names in events.items():
            if diagnostic and group!="G1":continue
            controller = {"":"ctest-profile","argv-":"ctest-route","match-":"ctest-matched"}[key]
            dest = Path(f"ctest/{key}p{pad}-{group}")
            assert sha(dest/"reference.sha256") == sha(ref)
            text,_,_ = hold(f"ctest-{key}{pad}-{group}")
            assert f"command: bash tools/{controller} {pad} {group}" in text
            assert f"verified {k} arms, 4 distinct copies of each, {4*k*k} slots, 220 objects pre and post" in text
            copies = [l.split("\t") for l in (dest/"copies.tsv").read_text().splitlines()]
            assert len(copies)==len({l[4] for l in copies})==k*4
            assert [l[:4] for l in copies]==[[str(i),str(j),a,binary(a.removesuffix("_first"),pad)] for i,a in enumerate(arms) for j in range(4)]
            stream = iter((dest/"events.txt").read_text().splitlines())
            data = collections.defaultdict(list)
            for cycle in range(4):
                for rot in range(k):
                    for pos in range(k):
                        arm = arms[(pos-rot)%k]
                        copy = (cycle+rot)%4
                        assert next(stream) == f"# slot cycle={cycle} rot={rot} pos={pos} copy={copy} arm={arm}"
                        counters = {}
                        for metric in names:
                            j = json.loads(next(stream))
                            assert j["event"] == metric and j["event-runtime"]>0 and 99.5<=j["pcnt-running"]<=100
                            val = float(j["counter-value"])
                            assert val.is_integer() and val > 0
                            counters[metric] = int(val)
                        if group=="G1":
                            assert counters["page-faults"] >= counters["minor-faults"]
                            counters["cycles_total"] = counters["cycles:u"]+counters["cycles:k"]
                        for metric,value in counters.items():
                            data[(arm,metric)].append(value)
                        slots += 1
            assert next(stream,None) is None
            for (arm,metric),values in data.items():
                assert len(values)==k*4
                q = statistics.quantiles(values,n=4,method="inclusive")
                outrows.append((key+pad,group,arm,metric,len(values),*q))
    table("batched","pad group arm metric samples p25 median p75",outrows)
    assert slots==2184
    print("Batched ctest220 attribution",slots,"slots, 220 matching objects per arm before and after")
ctest_counts()

from attribution import compute
trace = compute(table,binary)

def validate_clocks(d,z):
    logs=[l.split("\t") for l in (d/"clocks.tsv").read_text().splitlines()]
    assert logs[0][3]=="start" and logs[-1][3]=="end"
    assert all(len(l)==8 and l[0]=="sweep-clock-v2" and l[1]==z["man_id"] and l[-1]=="0" for l in logs)
    assert len({l[2].split(".")[0] for l in logs})==1
    holds={l[2]:l for l in logs if l[3]=="held"}
    assert holds and len(holds)==sum(l[3]=="held" for l in logs)
    order=[]
    times=[]
    for k,h in holds.items():
        first,last=int(h[4]),int(h[5])
        cells=[l for l in logs if l[3]=="cell" and l[2]==k]
        assert len(cells)==int(h[6]) and 0 < (last-first)/1e9 < 120
        times.append((last-first)/1e9)
        assert [l[3] for l in logs if l[2]==k].count("verify")==1
        for c in cells:
            assert first<=int(c[4])<int(c[5])<=last
            order.append(int(c[6]))
    expected=[i+64 for i,(p,c) in enumerate((p,c) for p in PADS for c in ALL8)
              if (d/"results/raw"/f"p{p}-{c}-again.raw").exists()]
    assert order==list(range(64))+expected
    return times

def sweep_resources(d,t,reading,retest):
    filename=f"p{t['pad']}-{t['corpus']}" + ("-again" if retest else "") + ".raw"
    by_copy=collections.defaultdict(list)
    for line in (d/"results/raw"/filename).read_text().splitlines():
        if not line.startswith("sample "):continue
        row=dict(word.split("=",1) for word in line.split()[1:])
        if row["state"]!="self":continue
        point=tuple(int(row[m]) for m in ("wall_ns","faults","rss_kb"))
        assert point[0]>0 and min(point[1:])>=0
        by_copy[row["label"],row["copy"]].append(point)
    assert len(by_copy)==4*reading["copies"]
    assert all(len(v)==reading["rounds"] for v in by_copy.values())
    def aggregate(side):
        copies=[v for (label,_),v in by_copy.items() if label in {side,side+"-again"}]
        assert len(copies)==reading["copies"]*2
        return [statistics.mean(statistics.median(r[i] for r in one) for one in copies) for i in range(3)]
    before,after=aggregate("main"),aggregate("head")
    assert before[0]>0 and after[0]/before[0]==reading["ratio"]
    return (d.name,t["corpus"],t["pad"],"again" if retest else "first",reading["rounds"],*before,*after,after[1]-before[1])

def sweeps():
    usage=[]
    cells=[]
    summary=[]
    for key,pair in sorted(sweep_pairs.items()):
        a,b,level=pair
        d=Path("sweeps")/key
        native_check(a,level)
        native_check(b,level)
        lines=(d/"manifest").read_text().splitlines()
        assert len(lines)==19
        hdr=lines[0].split()
        assert hdr[:2]==["sweep-v2",",".join(ALL8)]
        for side,arm,i in (("base",a,0),("head",b,1)):
            setting = ["buster-cc","-O0"] if level=="0" else ["buster-opt","-O2" if arm=="opt" else "--wf-opt+-O2"]
            assert hdr[2+i*2:4+i*2]==setting
            batch="".join(f"{binary(arm,p)}  {side}/p{p}/buster-cc\n" for p in sorted(PADS,key=lambda p:f"p{p}/buster-cc"))
            h=hashlib.sha256(batch.encode()).hexdigest()
            assert hdr[6+i]==arm+"-"+h[:16]
            assert batch.splitlines()==lines[2+8*i:10+8*i]
        assert lines[1]==timers["tools/wf_bench"]+"  wf_bench"
        assert lines[-1]=="9a0df3ff7959a3314ffd50fc787e64c09e7ec53aa7c7d8e929f804d28ff7140f  wavefront-inputs"
        assert (d/"status").read_text().strip()=="0"
        assert (d/"owner").read_text().splitlines()==["codex-7187-lexer",f"Buster #7187 {b} over {a} -O{level}","https://github.com/buster14a/buster/issues/7187"]
        assert (d/"machine").read_text().strip()==cpu
        assert "SOURCE_DATE_EPOCH=1700000000 ./wf_bench --sweep --clocks run ." in (d/"start").read_text()
        z=verify_sweep_dir(d,key,ALL8)
        assert z["init_n"]==64 and z["report"] and z["report"]["rc"]==z["computed_rc"]==int((d/"verdict").read_text())
        duration=validate_clocks(d,z)
        print("sweep",key,z["man_id"],64,"initial",z["ret_n"],"retests",z["short_n"],"short",z["over_n"],"over",z["worst_cells"],z["worst_val"],"in",len(duration),"holds")
        for t in z["cells"]:
            first,deciding = t["first"],t["deciding"]
            usage.append(sweep_resources(d,t,first,False))
            if t["retested"]:usage.append(sweep_resources(d,t,deciding,True))
            cells.append((key,a,b,level,t["corpus"],t["pad"],first["ratio"],first["rounds"],first["short_upper"],
                          int(t["retested"]),deciding["ratio"],deciding["control"],deciding["spread"],deciding["rounds"],int(t["over"])))
        for c in ALL8+["all"]:
            subset=[t for t in z["cells"] if t["corpus"]==c or c=="all"]
            worst=max(subset,key=lambda t:t["deciding"]["ratio"])
            summary.append((key,a,b,level,c,len(subset),sum(t["retested"] for t in subset),sum(t["over"] for t in subset),
                            statistics.mean(t["deciding"]["ratio"] for t in subset),worst["deciding"]["ratio"],worst["corpus"],worst["pad"]))
    assert len(cells)==704 and len(usage)==708
    assert {d.name for d in Path("sweeps").iterdir() if d.is_dir()}==set(sweep_pairs)
    table("resources","pair corpus pad pass rounds base_ns base_faults base_rss_kb new_ns new_faults new_rss_kb delta_faults",usage)
    table("cells","pair base candidate level corpus pad first first_rounds upper_if_short retested deciding control spread rounds over",cells)
    table("sweeps","pair base candidate level corpus cells retests over mean worst worst_corpus pad",summary)

def startup():
    data=[]
    summary=[]
    hold("verify-footer")
    corrected=(small/"preflight-footer-check").read_text()
    assert "16/16 binaries verified (3,536/3,536 exact ELF objects" in corrected
    assert (small/"list.sha256").read_text().splitlines()[1].split()[0]==sha(small/"list")
    assert len((small/"list").read_text().splitlines())==220
    for key,pair in sorted(small_pairs.items()):
        a,b,level=pair
        for arm in (a,b):native_check(arm,"0" if level=="default" else level)
        prefixes=("00","00") if level=="0" else ("02" if a=="opt" else "E2","E2")
        if level=="default":prefixes=("no","no")
        pre=None
        staged=[r.split("\t") for r in (small/f"{key}.tsv").read_text().splitlines()]
        assert len(staged)==16 and len({(r[0],r[1]) for r in staged})==16
        for arm,pad,pfx,size,h,relative in staged:
            assert arm in (a,b) and pad in PADS
            assert pfx==prefixes[int(arm==b)] and h==binary(arm,pad) and relative==f"{arm}/p{pad}/buster-cc"
            if pad=="0":assert size==sizes[arm]["file"]
        for phase in ("preflight","postflight"):
            log=(small/f"{key}.{phase}").read_text()
            assert phase.upper()+"_PASS" in log
            assert "sha256="+tiny_tools["tools/tiny"] in log
            assert "sha256="+(small/"list.sha256").read_text()[:64] in log
            assert log.count("VERIFY_DONE spawned_processes=220 ")==2 and log.count("VERIFY_START ")==2
            shape=re.findall(r"stack_ptrs=(\d+) stack_bytes=(\d+)",log)
            assert len(shape)==2 and len(set(shape))==1
            assert "inputs_content_sha256=c3d04e616b1d58df0405747eadf43afbac9982c21dbe06a11bbaa72961e8e948" in log
            checked=[l.split("\t") for l in log.splitlines() if l.startswith((a+"\t",b+"\t"))]
            assert len(checked)==16 and len({tuple(l[4:]) for l in checked})==1
            assert {(l[0],l[1]) for l in checked}=={(arm,"p"+p) for arm in (a,b) for p in PADS}
            for l in checked:
                assert l[2]==prefixes[int(l[0]==b)] and l[3]==binary(l[0],l[1][1:])
                assert l[4:7]==["1024","1321aaf3caad1bd13acde410f0a8aeea3b3dbe4b13aa1d5a0891d909544fef38","220"]
            if key=="packed0":
                assert checked==[l.split("\t") for l in corrected.splitlines() if l.startswith(("cc\t","packed\t"))]
            if pre is not None:assert pre==checked
            pre=checked
            hold(f"{key}-{phase}")
        for w in ("tiny","ctest220"):
            divisor=220 if w=="ctest220" else 1
            results=[]
            for p in PADS:
                path=small/"runs"/key/w/("p"+p)
                decision=json.loads((path/"decision.json").read_text())
                assert (decision["pair"],decision["arm_a"],decision["arm_b"],decision["workload"],decision["pad"])==(key,a,b,w,p)
                attempts=sorted(path.glob("attempt-*"))
                assert len(attempts)==1+decision["retested"]
                for i,attempt in enumerate(attempts,1):
                    sets=2*i
                    assert attempt.name==f"attempt-{i}-n{sets}"
                    meta=json.loads((attempt/"meta.json").read_text())
                    assert (meta["arm_a"],meta["arm_b"],meta["pad"],meta["sets"],meta["rounds"],meta["rc"])==(a,b,p,sets,25,0)
                    assert (meta["prefix_a"],meta["prefix_b"])==prefixes
                    assert (meta["sha_a"],meta["sha_b"])==(binary(a,p),binary(b,p))
                    assert meta["source_date_epoch"]==epoch and meta["status"]=="OK"
                    assert meta["launcher_sha256"]==tiny_tools["tools/tiny"] and meta["wf_bench_sha256"]==timers["tools/stock"]
                    args=meta["cmd"]
                    assert args[1:15]==["--pair","--both-orders","--equalize-stack","--core-cycles","--out-state","new","--repeat","2","--reps","25","--copies",str(sets),"--cpu","2"]
                    assert args.count(":::")==3 and args[0]=="<STAGE>/tools/stock"
                    assert args[15]=="--copy-dir" and args[17]=="--raw" and args[19:21]==["--","A1"]
                    assert args[18]==f"<STAGE>/{attempt}/raw.txt"
                    assert [args[i+1] for i,v in enumerate(args) if v==":::"]==["B1","B2","A2"]
                    for label,arm,precode in (("A1",a,prefixes[0]),("B1",b,prefixes[1]),("B2",b,prefixes[1]),("A2",a,prefixes[0])):
                        sub=args[args.index(label)+1:]
                        sub=sub[:sub.index(":::")] if ":::" in sub else sub
                        if w=="tiny":
                            flags={"no":[],"00":["-O0"],"02":["-O2"],"E2":["--wf-opt","-O2"]}[precode]
                            assert sub==[f"<STAGE>/bins/{arm}/p{p}/buster-cc",*flags,"-c","<STAGE>/int.c","-o","{out}"]
                        else:
                            ptrs,bytes_={"no":("2","40"),"00":("2","40"),"02":("2","49"),"E2":("1","40")}[precode]
                            target=str(Path(args[16]).parent/"u")
                            lhash=(small/"list.sha256").read_text().split()[0]
                            assert sub==["<STAGE>/tools/tiny","--copy-bin-dir",target,"--list","<STAGE>/small/list",
                                         "--expect-list-sha256",lhash,"--expect-count","220","--out","{out}","--keep-last",
                                         "--prefix",precode,"--pad-ptrs",ptrs,"--pad-bytes",bytes_],(key,w,p,precode,ptrs,bytes_)
                    if w=="ctest220":
                        copies=json.loads((attempt/"copy-inodes.json").read_text())
                        assert len(copies)==len({r["ino"] for r in copies})==4*sets
                        for j,copy in enumerate(copies):
                            side="a" if j%4 in (0,3) else "b"
                            assert copy["unit"]==f"u{j:02d}" and copy["sha256"]==meta["sha_"+side]
                    raw=attempt/"raw.txt"
                    assert meta["raw_sha256"]==sha(raw)
                    measured=parse_and_validate_both_orders_raw(raw,want_sets=sets,want_rounds=25,require_cycles=True)
                    assert measured["exact_over_1pct"]==meta["exact_over_1pct"] and measured["faults_delta"]==meta["faults_delta"]
                    assert measured["geom_wall_ratio"]==meta["geom_wall_ratio"]
                    holdtext,dates,duration=hold(f"small-{key}-{w}-{p}-{sets}")
                    assert dates[0]==meta["utc_start"] and abs(round(duration,3)-meta["dur_s"])<0.00001
                    assert granted_args(holdtext)==args
                    if not key.startswith("embed"):assert dates[1]==meta["utc_end"]
                    verify_printed_ci_text((attempt/"wf_bench.stdout.txt").read_text(),measured["wall_ci"],measured["cycles_ci"],str(path))
                    if i==1:
                        assert measured["exact_over_1pct"]==decision["first_over_1pct"]==decision["retested"]
                        assert measured["geom_wall_ratio"]==decision["first_ratio"]
                    for metric in ("wall_ci","cycles_ci"):
                        for kind in ("files","rounds"):
                            for field in ("ratio","low","high"):
                                assert math.isclose(measured[metric][kind][field],meta[metric][kind][field],rel_tol=1e-12)
                assert measured["geom_wall_ratio"]==decision["deciding_ratio"]
                assert measured["exact_over_1pct"]==decision["deciding_over_1pct"]
                assert measured["faults_delta"]==decision["deciding_faults_delta"]
                faults=measured["faults_delta"]/divisor
                ci=measured["wall_ci"]
                results.append((decision["deciding_ratio"],p,faults,int(decision["retested"]),int(decision["deciding_over_1pct"])))
                data.append((key,a,b,level,w,p,decision["first_ratio"],int(decision["retested"]),decision["deciding_ratio"],
                             ci["files"]["low"],ci["files"]["high"],ci["rounds"]["ratio"],ci["rounds"]["low"],ci["rounds"]["high"],
                             measured["cycles_ci"]["files"]["ratio"],measured["cycles_ci"]["rounds"]["ratio"],
                             measured["cycles_ci"]["files"]["low"],measured["cycles_ci"]["files"]["high"],
                             measured["cycles_ci"]["rounds"]["low"],measured["cycles_ci"]["rounds"]["high"],
                             measured["mean_med_cyc_a"]/divisor,measured["mean_med_cyc_b"]/divisor,
                             measured["mean_med_wall_ns_a"]/divisor,measured["mean_med_wall_ns_b"]/divisor,
                             measured["mean_med_faults_a"]/divisor,measured["mean_med_faults_b"]/divisor,faults))
            worst=max(results,key=lambda r:r[0])
            ties=[r[1] for r in results if r[0]==worst[0]]
            aggregate=statistics.mean(r[2] for r in results)
            summary.append((key,a,b,level,w,worst[0],worst[1],sum(r[3] for r in results),sum(r[4] for r in results),min(r[2] for r in results),aggregate,max(r[2] for r in results),sum(r[2]>0 for r in results),",".join(ties)))
            print("startup",key,w,"worst",worst[0],",".join(ties),"faults/file",aggregate)
    table("tiny-cells","pair base candidate level workload pad first retested deciding files_low files_high rounds rounds_low rounds_high cycles_files cycles_rounds cyc_files_low cyc_files_high cyc_rounds_low cyc_rounds_high base_cycles new_cycles base_ns new_ns base_faults new_faults delta_per_file",data)
    table("tiny","pair base candidate level workload worst pad retests over min_faults_delta mean_faults_delta max_faults_delta pads_faults_up tied_worst_pads",summary)

def check_startup_order():
    got=collections.defaultdict(dict)
    for line in (checks/"startup-order.tsv").read_text().splitlines():
        unit,arm,order,caller,h=line.split("\t")
        assert arm not in got[unit] and len(h)==64
        got[unit][arm]=h
        if arm in ("embed2","eager"):
            assert order=="entered-libc,entered-lexer" and caller.startswith("wf_cc_exec_opt_cold")
        elif unit in ("int","00001","local-null","header-null"):
            assert order=="entered-lexer" and caller=="-"
        else:
            assert order=="entered-lexer,entered-libc" and caller.startswith("wf_b1_decode_str_to_rodata")
    assert set(got)==set("int 00001 00056 00216 00220 local-null local-string header-null header-string".split())
    for perarm in got.values():
        assert set(perarm)==set("opt embed2 eager lazy lean packed pool".split()) and len(set(perarm.values()))==1
    print("GDB startup sequence",sum(map(len,got.values())),"runs, 9 matched inputs")
    return got
start_objects=check_startup_order()

def separate_children(extra=""):
    per_file=[]
    sums=[]
    inputs=rows(checks/"unit-classes.tsv")
    assert [r["unit"] for r in inputs]==[f"{i:05d}.c" for i in range(1,221)]
    expected_hash=(small/"list.sha256").read_text().split()[0]
    counted=0
    prefix=extra+"-" if extra else ""
    cases=[("0","0"),("2","0")]
    if not extra:cases.append(("2","2112"))
    for level,pad in cases:
        path=Path(f"{prefix}children/O{level}-p{pad}")
        arms=["cc","base","embed","lean","order","packed"] if level=="0" else ["opt","embed2","lazy","twin","lean","order","packed"]
        if extra:
            compare=["paired","packed"] if extra=="match" else ["packed","pool"]
            arms=(["cc","embed"] if level=="0" else ["opt","embed2"])+compare
            assert (checks/f"native/{compare[0] if extra=='match' else compare[1]}-O{level}-p0.tsv").read_bytes()==(checks/f"native/{arms[0]}-O{level}-p0.tsv").read_bytes()
        k=len(arms)
        log=hold(f"{prefix}units-{level}-{pad}")[0]
        assert f"verified {4*k*k} sets of 220 individual children, {k} programs" in log
        copies=[l.split("\t") for l in (path/"copies.tsv").read_text().splitlines()]
        assert len(copies)==len({r[-1] for r in copies})==k*4
        assert [x[:4] for x in copies]==[[str(i),str(j),a,binary(a,pad)] for i,a in enumerate(arms) for j in range(4)]
        objects=next(r.split("\t") for r in (small/f"embed{level}.preflight").read_text().splitlines() if r.startswith(arms[0]+"\tp0\t"))
        total_bytes,final_sha=int(objects[7]),objects[-1]
        data=collections.defaultdict(list)
        sizes={}
        footprint=set()
        records=iter((path/"units.tsv").read_text().splitlines())
        for cycle in range(4):
            for rot in range(k):
                for pos in range(k):
                    i=(pos-rot)%k
                    arm,copy=arms[i],(cycle+rot)%4
                    assert next(records)==f"# slot cycle={cycle} rot={rot} pos={pos} copy={copy} arm={arm}"
                    sum_faults=sum_bytes=0
                    for idx in range(1,221):
                        unit,m,n,size=map(int,next(records).split("\t"))
                        assert unit==idx and m>0 and n==0 and size>0
                        assert sizes.setdefault(idx,size)==size
                        data[arm,idx].append(m+n)
                        sum_faults+=m+n
                        sum_bytes+=size
                        counted+=1
                    assert sum_bytes==total_bytes
                    f=dict(field.split("=",1) for field in next(records).split()[1:])
                    assert f["ino"]==copies[4*i+copy][-1] and f["expected_procs"]=="220" and f["list_sha256"]==expected_hash
                    assert f["prefix"]==("00" if level=="0" else "02" if i==0 else "E2")
                    footprint.add((f["stack_ptrs"],f["stack_bytes"]))
                    assert next(records)==f"VERIFY_DONE spawned_processes=220 list_sha256={expected_hash}"
                    u=dict(field.split("=",1) for field in next(records).split()[1:])
                    assert int(u["child_minflt"])==sum_faults and int(u["child_majflt"])==0
                    assert next(records)==final_sha
        assert len(footprint)==1 and next(records,None) is None
        for arm in arms:
            subsets=collections.defaultdict(list)
            for i,r in enumerate(inputs,1):
                obs=data[arm,i]
                assert len(obs)==k*4
                base=statistics.median(data[arms[0],i])
                med=statistics.median(obs)
                delta=med-base
                q=statistics.quantiles(obs,n=4,method="inclusive")
                per_file.append((level,pad,arm,r["unit"],r["literal_include"],len(obs),sizes[i],base,q[0],med,q[2],delta))
                for key in ("all","include" if int(r["literal_include"]) else "other"):
                    subsets[key].append((med,delta))
            for key,vals in sorted(subsets.items()):
                d=[x[1] for x in vals]
                sums.append((level,pad,arm,key,len(d),statistics.mean(x[0] for x in vals),statistics.mean(d),
                             min(d),max(d),sum(x<0 for x in d),d.count(0),sum(x>0 for x in d)))
    assert counted==(28160 if extra else 117920)
    table(prefix+"file-faults","level pad arm unit literal_include samples object_bytes reference p25 median p75 delta",per_file)
    table(prefix+"file-groups","level pad arm group files mean_median mean_delta low high fewer tied more",sums)
    print(prefix+"individual wait4 attribution",counted,"successful children, no major faults")
separate_children()
separate_children("pool")
separate_children("match")

def read_faults():
    loads=collections.defaultdict(list)
    for r in rows(checks/"loads.tsv"):
        assert r["sha256"]==binary(r["arm"],0)
        loads[r["arm"]].append((int(r["start"],0),int(r["end"],0),r["permissions"]))
    result=[]
    def profile(unit,arm,f):
        raw=f.read_text().splitlines()
        assert raw
        region=collections.Counter()
        for event in raw:
            tag,addr=event.split()[:2]
            assert tag=="page-faults:"
            if addr=="<dynamic>":region["other"]+=1
            else:
                x=int(addr,16)
                k,=[k for a,b,k in loads[arm] if a<=x<b]
                region[k]+=1
        assert sum(region.values())==len(raw) and region.keys()<={"R","RE","RW","other"}
        index=next((i+1 for i,line in enumerate(raw) if "__libc_start_main_impl" in line),0)
        result.append((unit,arm,len(raw),region["R"],region["RE"],region["RW"],region["other"],index))
        return len(raw)
    for f in sorted(Path("faults").glob("*.txt")):
        arm,level=f.stem.split("-")
        profile("int-O"+level,arm,f)
    for unit,probe in ((1,"child"),(56,"child"),(216,"child"),(220,"child"),(216,"pool"),(220,"pool"),(1,"match"),(220,"match")):
        root=Path(f"{probe}-trace/{unit:05d}")
        data=[row.split("\t") for row in (root/"index.tsv").read_text().splitlines()]
        arms=["opt","packed","pool"] if probe=="pool" else ["opt","embed2","lazy","twin","lean","order","packed"]
        if probe=="match":arms=["opt","paired","packed"]
        assert [r[0] for r in data]==arms
        assert len({(r[2],r[3]) for r in data})==1
        assert f"verified {unit:05d} in {len(arms)} arms" in hold(f"{probe}-trace-{unit}")[0]
        label=probe+"-" if probe!="child" else ""
        for arm,h,obj,n,count in data:
            assert h==binary(arm,0) and int(n)>0 and len(obj)==64
            assert obj==start_objects[f"{unit:05d}"]["opt"]
            assert int(count)==profile(f"{label}{unit:05d}.c",arm,root/(arm+".txt"))
    table("fault-attribution","unit arm events readonly executable writable other first_libc_start_sample",result)
    assert len(result)==52
    print("Fault samples",len(result),"profiles by PT_LOAD permissions, 8 source comparisons")
read_faults()

sweep_pairs={
    "embed0":("cc","embed","0"),
    "embed2":("opt","embed2","2"),
    "lean0":("cc","lean","0"),
    "lean2":("opt","lean","2"),
    "packed2":("opt","packed","2"),
    "packed0":("cc","packed","0"),
    "delta0":("embed","packed","0"),
    "delta2":("embed2","packed","2"),
    "fresh0":("base","packed","0"),
    "match2":("paired","packed","2"),
    "match0":("paired","packed","0"),
}
small_pairs={k:sweep_pairs[k] for k in ("embed0","embed2","lean0","lean2","packed0","packed2","delta0","delta2","match2","match0")}
small_pairs["historical"]=("base","packed","default")
small_pairs["table2"]=("paired","shifted","2")
small_pairs["table0"]=("packed","shifted","0")
assert len(small_pairs)==13
assert {f.stem for f in small.glob("*.postflight")}==set(small_pairs)
assert {f.stem for f in small.glob("*.preflight")}==set(small_pairs)
sweeps()
startup()

def extra_sets(keys,wide_keys):
    confirmed=[]
    worst={(r["pair"],r["workload"]):r["pad"] for r in rows(out/"tiny.tsv")}
    for primary in keys:
        a,b,level=small_pairs[primary]
        selected=[(primary+"-copies",work,worst[primary,work]) for work in ("tiny","ctest220")]
        if primary in wide_keys:
            for c in rows(out/"tiny-cells.tsv"):
                if c["pair"]!=primary or c["pad"]==worst[primary,c["workload"]]:continue
                if any(float(c[ci+"_low"])<=1.01<=float(c[ci+"_high"]) for ci in ("files","rounds")):
                    selected.append((primary+"-wide",c["workload"],c["pad"]))
        for k,work,p in selected:
            n=4 if primary=="packed2" and work=="ctest220" else 8
            d=small/f"runs/{k}/{work}/p{p}/attempt-1-n{n}"
            meta=json.loads((d/"meta.json").read_text())
            assert (meta["status"],meta["rc"],meta["attempt"],meta["pad"],meta["sets"],meta["rounds"])==("OK",0,1,p,n,25)
            assert (meta["pair"],meta["workload"],meta["arm_a"],meta["arm_b"])==(k,work,a,b)
            assert (meta["sha_a"],meta["sha_b"])==(binary(a,p),binary(b,p))
            assert meta["launcher_sha256"]==tiny_tools["tools/tiny"] and meta["wf_bench_sha256"]==timers["tools/stock"]
            assert meta["source_date_epoch"]==epoch
            baseline=small/f"runs/{primary}/{work}/p{p}/attempt-1-n2"
            orig=json.loads((baseline/"meta.json").read_text())
            for field in ("prefix_a","prefix_b","arm_a","arm_b","sha_a","sha_b"):
                assert meta[field]==orig[field]
            def normalized(cmd):
                return [re.sub(r"/dev/shm/tc_[^/]+/","<work>/",arg) for arg in cmd[cmd.index("--")+1:]]
            assert normalized(meta["cmd"])==normalized(orig["cmd"])
            args=meta["cmd"]
            assert args[1:15]==["--pair","--both-orders","--equalize-stack","--core-cycles","--out-state","new","--repeat","2","--reps","25","--copies",str(n),"--cpu","2"]
            if work=="ctest220":
                copies=json.loads((d/"copy-inodes.json").read_text())
                assert len(copies)==len({r["ino"] for r in copies})==4*n
                for j,copy in enumerate(copies):
                    side="a" if j%4 in (0,3) else "b"
                    assert copy["unit"]==f"u{j:02d}" and copy["sha256"]==meta["sha_"+side]
            text,dates,duration=hold(f"small-{k}-{work}-{p}-{n}")
            assert dates==[meta["utc_start"],meta["utc_end"]] and abs(round(duration,3)-meta["dur_s"])<0.00001
            assert granted_args(text)==args
            raw=d/"raw.txt"
            assert sha(raw)==meta["raw_sha256"]
            q=parse_and_validate_both_orders_raw(raw,want_sets=n,want_rounds=25,require_cycles=True)
            assert q["faults_delta"]==meta["faults_delta"] and q["geom_wall_ratio"]==meta["geom_wall_ratio"]
            assert q["exact_over_1pct"]==meta["exact_over_1pct"]
            verify_printed_ci_text((d/"wf_bench.stdout.txt").read_text(),q["wall_ci"],q["cycles_ci"],str(d))
            values=[q[metric][group][field] for metric in ("wall_ci","cycles_ci") for group in ("files","rounds")
                    for field in ("ratio","low","high")]
            divisor=220 if work=="ctest220" else 1
            confirmed.append((primary,work,p,n,*values,q["faults_delta"]/divisor,"worst" if k.endswith("-copies") else "interval"))
            print("Supplement",primary,work,p,n,"sets",values[0],"faults/file",q["faults_delta"]/divisor)
    table("supplement","pair workload pad sets files files_low files_high rounds rounds_low rounds_high cycles_files cf_low cf_high cycles_rounds cr_low cr_high delta_per_file selection",confirmed)
extra_sets(("packed0","packed2"),("packed0","packed2"))

def audit_holds():
    periods=[]
    for f in Path("holds").glob("*.log"):
        text,dates,duration=hold(f.stem)
        assert "0-9,11-15" in text.splitlines()
        assert "exclusive.sh: other processes busy" not in text
        periods.append((dates[0],dates[1],f.stem,round(duration,6)))
    periods.sort()
    assert all(prev[1]<=nxt[0] for prev,nxt in zip(periods,periods[1:]))
    table("grants","start_utc end_utc label seconds",periods)
    # Sweep receipts use the target's monotonic clock. Assess them separately.
    monotonic=[]
    for pair in sweep_pairs:
        for line in Path("sweeps",pair,"clocks.tsv").read_text().splitlines():
            h=line.split("\t")
            if h[3]=="held":
                monotonic.append((int(h[4]),int(h[5]),pair,h[2],int(h[6]),(int(h[5])-int(h[4]))/1e9))
    monotonic.sort()
    assert all(prev[1]<=nxt[0] for prev,nxt in zip(monotonic,monotonic[1:]))
    table("sweep-grants","start_ns end_ns pair request cells seconds",monotonic)
    assert sum(q[-2] for q in monotonic)==len(rows(out/"resources.tsv"))
    assert len(monotonic)==58
    print("Successful short grants",len(periods),"auxiliary, max",max(q[-1] for q in periods),"s,",
          len(monotonic),"sweep, max",round(max(q[-1] for q in monotonic),6),"s")
audit_holds()

def table_swap_probe():
    assert (checks/"seat-routes.tsv").read_text().endswith("PASS\n")
    for level,ref in (("2","opt"),("0","cc")):
        assert (checks/f"native/seat-O{level}-p0.tsv").read_bytes()==(checks/f"native/{ref}-O{level}-p0.tsv").read_bytes()
    keys=("file","exec_sum","text","rodata","lexer_ro","dormant_ro","bss","cores","hot4_bytes","entry_pc","tile_pc","core_pc","below_end","front_start","opts")
    assert all(sizes["packed"][key]==sizes["seat"][key] for key in keys)
    proof=(build/"seat.log").read_text()
    assert "Exactly two named symbol addresses moved" in proof and binary("seat",0) in proof
    assert re.findall(r"changed bytes under swap (\d+)",proof)==["230","18","0"]
    refs=rows(checks/"seat-instructions.tsv")
    assert len(refs)==6 and sum(s["address_kind"]=="rip" for s in refs)==1
    assert all({s["packed"],s["shifted"]}=={"0x410880","0x4203c0"} for s in refs)
    for phase in ("preflight","postflight-fresh"):
        text=hold("seat-"+phase)[0]
        for ref in ("seat","packed","paired"):
            for prefix in ("00","E2"):
                assert f"{prefix} {ref} {binary(ref,0)} 1321aaf3caad1bd13acde410f0a8aeea3b3dbe4b13aa1d5a0891d909544fef38" in text
    runs=[]
    for trial,arm,precode in (("shift2","packed","E2"),("private2","paired","E2"),("shift0","packed","00")):
        d=small/f"runs/{trial}/tiny/p0/attempt-1-n8"
        meta=json.loads((d/"meta.json").read_text())
        assert (meta["status"],meta["rc"],meta["attempt"],meta["pad"],meta["sets"],meta["rounds"])==("OK",0,1,"0",8,25)
        assert meta["prefix_a"]==meta["prefix_b"]==precode
        assert meta["source_date_epoch"]==epoch
        assert meta["wf_bench_sha256"]==timers["tools/stock"]
        assert (meta["pair"],meta["workload"],meta["arm_a"],meta["arm_b"])==(trial,"tiny",arm,"seat")
        assert (meta["sha_a"],meta["sha_b"])==(binary(arm,0),binary("seat",0))
        text,dates,duration=hold(f"small-{trial}-tiny-0-8")
        assert dates==[meta["utc_start"],meta["utc_end"]] and abs(round(duration,3)-meta["dur_s"])<0.00001
        args=meta["cmd"]
        assert granted_args(text)==args
        assert args[1:15]==["--pair","--both-orders","--equalize-stack","--core-cycles","--out-state","new","--repeat","2","--reps","25","--copies","8","--cpu","2"]
        for label,target in (("A1",arm),("B1","seat"),("B2","seat"),("A2",arm)):
            sub=args[args.index(label)+1:]
            sub=sub[:sub.index(":::")] if ":::" in sub else sub
            flags=["-O0"] if precode=="00" else ["--wf-opt","-O2"]
            assert sub==[f"<STAGE>/bins/{target}/p0/buster-cc",*flags,"-c","<STAGE>/int.c","-o","{out}"]
        raw=d/"raw.txt"
        assert sha(raw)==meta["raw_sha256"]
        q=parse_and_validate_both_orders_raw(raw,want_sets=8,want_rounds=25,require_cycles=True)
        assert q["faults_delta"]==meta["faults_delta"] and q["geom_wall_ratio"]==meta["geom_wall_ratio"]
        verify_printed_ci_text((d/"wf_bench.stdout.txt").read_text(),q["wall_ci"],q["cycles_ci"],str(d))
        values=[q[metric][group][field] for metric in ("wall_ci","cycles_ci") for group in ("files","rounds")
                for field in ("ratio","low","high")]
        runs.append((trial,arm,precode[-1],*values,q["mean_med_faults_a"],q["mean_med_faults_b"],q["faults_delta"]))
    table("table-swap","probe reference level files files_low files_high rounds rounds_low rounds_high cycles_files cf_low cf_high cycles_rounds cr_low cr_high base_faults new_faults delta",runs)
    print("Table-swap attribution",[(r[0],r[3],r[-1]) for r in runs])
table_swap_probe()

def audit_ledgers():
    expected=collections.defaultdict(list)
    for path in (small/"runs").glob("*/*/p*/attempt-*/meta.json"):
        d=json.loads(path.read_text())
        key=d["pair"]
        name="contrast" if key in ("shift2","private2","shift0") else "copies" if key.endswith("-copies") else "wide" if key.endswith("-wide") else "locks"
        v="OVER" if d["exact_over_1pct"] else "WITHIN"
        expected[name].append("\t".join((d["utc_start"],d["utc_end"],f'{d["dur_s"]:.3f}',key,d["workload"],"p"+d["pad"],
                              path.parent.name,"rc=0",v,f'{d["geom_wall_ratio"]:.12f}',f'{d["faults_delta"]:+.4f}')))
    assert set(expected)=={"copies","wide","locks","contrast"}
    for kind,e in sorted(expected.items()):
        ledger=(small/(kind+"-ledger.tsv")).read_text().splitlines()
        if kind=="locks":
            assert ledger[0].startswith("utc_start\tutc_end\tdur_s\t")
            ledger=ledger[1:]
        assert sorted(ledger)==sorted(e)
        print("Startup ledger",kind,len(e),"attempts")
audit_ledgers()
def mapping():
    text,_,_=hold("mapping")
    f=checks/"window.tsv"
    assert sha(f)+"  window.tsv" in text
    assert "4096" in text.splitlines()
    data=iter(rows(f))
    totals=collections.defaultdict(list)
    for r in range(16):
        for i in range(48):
            page=16+(r*7+i)%48
            offset={16:0x10880,32:0x203c0}.get(page,page*4096)
            for j in range(2):
                arm=("packed","shifted")[j^((i+r)&1)]
                row=next(data)
                assert (row["arm"],row["rotation"],row["offset"])==(arm,str(r),hex(offset))
                assert int(row["mask_minflt"])==1
                totals[arm,offset].append(int(row["second_minflt"]))
    assert next(data,None) is None
    d=[]
    for (arm,off),v in sorted(totals.items()):
        assert len(v)==16
        assert v==([0] if 0x20000<=off<0x30000 else [1])*16
        d.append((arm,hex(off),hex(0x400000+off),len(v),v.count(0),v.count(1),sum(v)))
    table("mapping","arm file_offset image_address trials no_second_fault one_second_fault total_second_faults",d)
    print("Fault-around check",sum(len(v) for v in totals.values()),"fresh mappings")
mapping()
