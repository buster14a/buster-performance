#!/usr/bin/env python3
import os, sys, glob

BASE = os.path.expanduser("~/buster-fast-bench/census-5249-warm-stack")
OUT_MAN = os.path.join(BASE, "manifests")
os.makedirs(OUT_MAN, exist_ok=True)

CORPUS = "/var/lib/buster-9700x/corpora/preprocessor-391e729af658"
CTEST = os.path.expanduser("~/buster-fast-bench/4332-claude/build/c-testsuite/tests/single-exec")
LUA_SRC = os.path.expanduser("~/buster-fast-bench/census-5321-5287/corpora/lua-5.4.8/src")
RAD_ROOT = os.path.expanduser("~/buster-fast-bench/census-5254-5282-5289/corpora/rad")
RAD_BUILD = os.path.join(RAD_ROOT, "raddebugger/build")

WF_CC = os.path.join(BASE, "bin/buster-wf-cc")
WF_CLIENT = os.path.join(BASE, "bin/wf_client_nostdlib")
SHM = "/dev/shm/census_5249"

def collect_musl():
    src_dir = os.path.join(CORPUS, "libc/musl/src")
    subdirs = sorted(d for d in os.listdir(src_dir)
                     if not d.startswith(".") and os.path.isdir(os.path.join(src_dir, d)))
    seen = set()
    files = []
    for p in (0, 1):
        for sd in subdirs:
            d = os.path.join(src_dir, sd, "x86_64") if p == 0 else os.path.join(src_dir, sd)
            if not os.path.isdir(d):
                continue
            for fn in sorted(os.listdir(d)):
                if fn.endswith(".c") and fn not in seen:
                    seen.add(fn)
                    files.append(os.path.join(d, fn))
    return files

def collect_lua():
    return sorted(os.path.join(LUA_SRC, fn) for fn in os.listdir(LUA_SRC)
                  if fn.endswith(".c") and fn != "luac.c")

def collect_ctest():
    return sorted(os.path.join(CTEST, fn) for fn in os.listdir(CTEST)
                  if fn.endswith(".c") and fn[0].isdigit())

def write_cmd_list(path, rows):
    with open(path, "w") as f:
        for cwd, argv in rows:
            f.write("\t".join([cwd] + argv) + "\n")

def make_corpus(name, cwd, flags, files, is_single=False):
    # Per-TU cold (buster-wf-cc) and Per-TU client (wf_client_nostdlib)
    rows_cold = []
    rows_cli = []
    rows_warm = []
    for src in files:
        base = os.path.basename(src)[:-2] + ".o"
        o_cold = f"{SHM}/{name}_cold/{base}"
        o_warm = f"{SHM}/{name}_warm/{base}"
        o_cli  = f"{SHM}/{name}_cli/{base}"
        rows_cold.append((cwd, [WF_CC] + flags + ["-c", src, "-o", o_cold]))
        rows_warm.append((cwd, [WF_CC] + flags + ["-c", src, "-o", o_warm]))
        rows_cli.append((cwd, [WF_CLIENT] + flags + ["-c", src, "-o", o_cli]))
    write_cmd_list(f"{OUT_MAN}/{name}_pertu_cold.tsv", rows_cold)
    write_cmd_list(f"{OUT_MAN}/{name}_pertu_warm.tsv", rows_warm)
    write_cmd_list(f"{OUT_MAN}/{name}_pertu_cli.tsv", rows_cli)

    # Batch 1c (single buster-wf-cc invocation writing into batch1 dir)
    if is_single:
        src = files[0]
        base = os.path.basename(src)[:-2] + ".o"
        write_cmd_list(f"{OUT_MAN}/{name}_batch1.tsv", [(cwd, [WF_CC] + flags + ["-c", src, "-o", f"{SHM}/{name}_batch1/{base}"])])
    else:
        write_cmd_list(f"{OUT_MAN}/{name}_batch1.tsv", [(f"{SHM}/{name}_batch1", [WF_CC] + flags + ["-c"] + files)])
        # 8-way balanced split by file size (greedy LPT matching #5268 balance)
        shards = [[] for _ in range(8)]
        loads = [0] * 8
        sized = sorted([(os.path.getsize(os.path.join(cwd, f) if not os.path.isabs(f) else f), f) for f in files], reverse=True)
        for sz, f in sized:
            i = min(range(8), key=lambda k: loads[k])
            shards[i].append(f)
            loads[i] += sz + 4096
        for s in shards:
            s.sort()
        rows_b8 = []
        for si, s in enumerate(shards):
            if s:
                rows_b8.append((f"{SHM}/{name}_batch8", [WF_CC] + flags + ["-c"] + s))
        write_cmd_list(f"{OUT_MAN}/{name}_batch8.tsv", rows_b8)
    print(f"manifest {name}: {len(files)} units")

musl_files = collect_musl()
musl_flags = [
    "-w", "-std=c99", "-nostdinc", "-ffreestanding", "-D_XOPEN_SOURCE=700",
    f"-I{CORPUS}/libc/musl/arch/x86_64",
    f"-I{CORPUS}/libc/musl/arch/generic",
    f"-I{CORPUS}/musl-generated/obj/src/internal",
    f"-I{CORPUS}/libc/musl/src/include",
    f"-I{CORPUS}/libc/musl/src/internal",
    f"-I{CORPUS}/musl-generated/obj/include",
    f"-I{CORPUS}/libc/musl/include",
]
make_corpus("musl", "/tmp", musl_flags, musl_files)

lua_files = collect_lua()
lua_flags = ["-w", "-std=gnu99", "-DLUA_COMPAT_5_3", "-DLUA_USE_LINUX"]
make_corpus("lua", "/tmp", lua_flags, lua_files)

ctest_files = collect_ctest()
ctest_flags = ["-w"]
make_corpus("ctest", "/tmp", ctest_flags, ctest_files)

sqlite_flags = ["-w", f"-I{CORPUS}/sqlite"]
make_corpus("sqlite3", "/tmp", sqlite_flags, [f"{CORPUS}/sqlite/sqlite3.c"], is_single=True)
make_corpus("shell", "/tmp", sqlite_flags, [f"{CORPUS}/sqlite/shell.c"], is_single=True)

rad_flags = [
    "-w", "-O0", "-g", "-mcx16",
    "-DBUILD_DEBUG=1", "-D_GNU_SOURCE", "-D_USE_MATH_DEFINES",
    "-Dstrdup=_strdup", "-Dgnu_printf=printf", "-DLNX_WM_ICON=1",
    "-DBUILD_GIT_HASH=\"5b0d5f6\"",
    "-DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103",
    "-nostdinc", "-I../src", "-I../local",
    "-I../../headers/gui/freetype2", "-I../../headers/gui/libpng16",
    "-isystem", "../../headers/gui", "-isystem", "../../headers/clang", "-isystem", "../../headers/system",
]
make_corpus("raddbg", RAD_BUILD, rad_flags, ["../src/raddbg/raddbg_main.c"], is_single=True)
make_corpus("radbin", RAD_BUILD, rad_flags, ["../src/radbin/radbin_main.c"], is_single=True)
