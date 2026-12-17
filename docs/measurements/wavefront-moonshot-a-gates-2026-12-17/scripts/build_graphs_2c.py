#!/usr/bin/env python3
"""Build exact DAG TSVs for replay_5307.c from real musl 1.2.5 and Lua 5.4.8 Makefiles + header traces."""
import fnmatch, json, os, sys
from collections import defaultdict

def build_lua_graphs(lua_list_path, lua_mk_path, out_dir):
    lua_files = [l.strip() for l in open(lua_list_path) if l.strip()]
    mk = open(lua_mk_path).read()
    deps_sec = mk.split("# DO NOT DELETE")[1].split("# (end of Makefile)")[0]
    joined = deps_sec.replace("\\\n", " ")
    hdr_to_objs = defaultdict(list)
    for line in joined.splitlines():
        line = line.strip()
        if ":" in line:
            tgt, rhs = line.split(":", 1)
            tgt = tgt.strip()
            if tgt == "luac.o":
                continue
            for dep in rhs.strip().split():
                if dep.endswith(".h"):
                    hdr_to_objs[dep].append(tgt)

    # Map basename.o -> node id (1-indexed)
    obj_to_id = {}
    for idx, f in enumerate(lua_files, 1):
        base = os.path.basename(f)
        obj = base[:-2] + ".o"
        obj_to_id[obj] = idx

    for mode in ("uniform", "2cohort"):
        path = os.path.join(out_dir, f"graph_lua33_{mode}.tsv")
        with open(path, "w") as out:
            out.write(f"# Lua 5.4.8 33-unit real GNU Make build graph ({mode})\n")
            for idx, f in enumerate(lua_files, 1):
                base = os.path.basename(f)
                obj = base[:-2] + ".o"
                cohort = "BASE"
                if mode == "2cohort" and base in ("llex.c", "lparser.c", "lcode.c"):
                    cohort = "CMCFLAGS_Os"
                out.write(f"NODE\t{idx}\tCC\t{cohort}\t0\t{base}\t{obj}\n")
            # Incremental cases:
            # 1-file .c edit (lapi.c, lvm.c)
            for cname in ("lapi.o", "lvm.o"):
                if cname in obj_to_id:
                    out.write(f"INCR\tedit_1file_{cname[:-2]}\t{obj_to_id[cname]}\n")
            # Real header edits from # DO NOT DELETE
            for hname in ("ljumptab.h", "lctype.h", "lcode.h", "lualib.h", "lauxlib.h", "lstring.h", "ldebug.h", "lobject.h", "llimits.h", "lua.h"):
                objs = [obj_to_id[o] for o in sorted(set(hdr_to_objs.get(hname, []))) if o in obj_to_id]
                if objs:
                    out.write(f"INCR\tedit_hdr_{hname}({len(objs)}u)\t" + " ".join(str(x) for x in objs) + "\n")

def build_musl_graphs(musl_list_path, musl_hdr_json_path, out_dir):
    musl_files = [l.strip() for l in open(musl_list_path) if l.strip()]
    hdr_info = json.load(open(musl_hdr_json_path)) if os.path.exists(musl_hdr_json_path) else {"picks": {}}
    picks = hdr_info.get("picks", {})

    # Generated-header DAG nodes matching upstream musl-1.2.5-Makefile lines 98-108:
    #   Node 1: obj/include/bits/alltypes.h (sed, ~1500 us)
    #   Node 2: obj/include/bits/syscall.h  (cp+sed, ~800 us)
    #   Node 3: obj/src/internal/version.h  (printf, ~500 us)
    #   Nodes 4..1339: the 1,336 C compile units (index i -> node id i + 4)
    for mode in ("uniform", "5cohort", "full_static_and_pic"):
        path = os.path.join(out_dir, f"graph_musl1336_{mode}.tsv")
        with open(path, "w") as out:
            out.write(f"# musl 1.2.5 1,336-unit real GNU Make build graph ({mode})\n")
            out.write("NODE\t1\tGEN\tGENH\t1500\tarch/x86_64/bits/alltypes.h.in\tobj/include/bits/alltypes.h\n")
            out.write("NODE\t2\tGEN\tGENH\t800\tarch/x86_64/bits/syscall.h.in\tobj/include/bits/syscall.h\n")
            out.write("NODE\t3\tGEN\tGENH_INT\t500\tVERSION\tobj/src/internal/version.h\n")

            def cohort_of(rel, suffix=""):
                if mode == "uniform":
                    return "BASE" + suffix
                sub = rel[len("src/"):]
                base = os.path.basename(rel)
                opt = any(fnmatch.fnmatch(sub, p) for p in ("internal/*.c", "malloc/*.c", "string/*.c"))
                memops = base in ("memcpy.c", "memmove.c", "memcmp.c", "memset.c")
                nossp = base in ("__libc_start_main.c", "__init_tls.c", "__stack_chk_fail.c", "__set_thread_area.c", "memset.c", "memcpy.c")
                parts = []
                if opt: parts.append("O3")
                if memops: parts.append("MEMOPS")
                if nossp: parts.append("NOSSP")
                base_c = "+".join(parts) if parts else "BASE"
                return base_c + suffix

            rel_to_nid = {}
            for idx, f in enumerate(musl_files):
                rel = f[f.index("/libc/musl/") + len("/libc/musl/"):]
                nid = idx + 4
                rel_to_nid[rel] = nid
                obj = "obj/" + rel[:-2] + ".o"
                out.write(f"NODE\t{nid}\tCC\t{cohort_of(rel)}\t0\t{rel}\t{obj}\n")
                out.write(f"EDGE\t1\t{nid}\n")
                out.write(f"EDGE\t2\t{nid}\n")
                if rel == "src/internal/version.c":
                    out.write(f"EDGE\t3\t{nid}\n")

            if mode == "full_static_and_pic":
                # Also emit the 1,336 .lo (-fPIC) targets for lib/libc.so (musl Makefile line 132)
                for idx, f in enumerate(musl_files):
                    rel = f[f.index("/libc/musl/") + len("/libc/musl/"):]
                    nid = idx + 4 + len(musl_files)
                    obj = "obj/" + rel[:-2] + ".lo"
                    out.write(f"NODE\t{nid}\tCC\t{cohort_of(rel, '+fPIC')}\t0\t{rel}\t{obj}\n")
                    out.write(f"EDGE\t1\t{nid}\n")
                    out.write(f"EDGE\t2\t{nid}\n")
                    if rel == "src/internal/version.c":
                        out.write(f"EDGE\t3\t{nid}\n")

            # Incremental cases (for static libc.a modes):
            if mode != "full_static_and_pic":
                for tag, rel_t in [("printf", "src/stdio/printf.c"), ("strlen", "src/string/strlen.c"), ("sin", "src/math/sin.c")]:
                    if rel_t in rel_to_nid:
                        out.write(f"INCR\tedit_1file_{tag}\t{rel_to_nid[rel_t]}\n")
                # Header edit cases from real musl-header-traces.txt
                for hname, idxs in sorted(picks.items(), key=lambda kv: len(kv[1])):
                    nids = [i + 4 for i in idxs]
                    if nids:
                        short_h = hname.replace("/", "_")
                        out.write(f"INCR\tedit_hdr_{short_h}({len(nids)}u)\t" + " ".join(str(x) for x in nids) + "\n")

if __name__ == "__main__":
    lua_list, lua_mk, musl_list, musl_hdr_json, out_dir = sys.argv[1:6]
    os.makedirs(out_dir, exist_ok=True)
    build_lua_graphs(lua_list, lua_mk, out_dir)
    build_musl_graphs(musl_list, musl_hdr_json, out_dir)
    print("Generated DAG TSVs in", out_dir)
