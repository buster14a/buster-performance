#!/usr/bin/env python3
"""Parse strace -f trace (handling <unfinished ...>/<... resumed>) to classify direct vs /bin/sh -c compiler invocations."""
import re, sys
from collections import Counter, defaultdict

def parse_trace(path, cc_match):
    parent = {}
    execs = defaultdict(list)
    syscalls = Counter()
    clone_flags = Counter()
    wait_args = Counter()
    pgid_calls = 0
    sigmask_calls = 0
    pipe_calls = 0
    dup2_calls = 0
    ppoll_calls = 0

    re_exec_full = re.compile(r'^(\d+)\s+execve\("([^"]+)",\s*(\[.*?\]),.*?\)\s*=\s*(\d+)')
    re_exec_unfin = re.compile(r'^(\d+)\s+execve\("([^"]+)",\s*(\[.*?)<unfinished')
    re_exec_res = re.compile(r'^(\d+)\s+<\.\.\.\s*execve\s+resumed>.*?\)\s*=\s*(-?\d+)')
    re_clone_full = re.compile(r'^(\d+)\s+(?:clone|clone3|vfork|fork)\((.*)\)\s*=\s*(\d+)')
    re_clone_unfin = re.compile(r'^(\d+)\s+(?:clone|clone3|vfork|fork)\((.*)<unfinished')
    re_clone_res = re.compile(r'^(\d+)\s+<\.\.\.\s*(?:clone|clone3|vfork|fork)\s+resumed>.*=\s*(\d+)')
    re_wait = re.compile(r'^(\d+)\s+(wait4|waitid|waitpid)\(([^,<\)]+)')

    pending_clone = {}
    pending_exec = {}

    with open(path, "r", errors="replace") as f:
        for line in f:
            line = line.strip()
            if not line:
                continue
            m = re.match(r'^(\d+)\s+([a-zA-Z0-9_]+)\(', line)
            if m:
                sc = m.group(2)
                syscalls[sc] += 1
                if sc == "setpgid": pgid_calls += 1
                elif sc == "rt_sigprocmask": sigmask_calls += 1
                elif sc in ("pipe", "pipe2"): pipe_calls += 1
                elif sc in ("dup2", "dup3"): dup2_calls += 1
                elif sc in ("ppoll", "pselect6", "poll"): ppoll_calls += 1

            # Clones / forks / vforks
            mc = re_clone_full.match(line)
            if mc:
                ppid, args, cpid = mc.group(1), mc.group(2), mc.group(3)
                parent[cpid] = ppid
                if "CLONE_VFORK" in args: clone_flags["CLONE_VFORK"] += 1
                elif "CLONE_VM" in args: clone_flags["CLONE_VM_OTHER"] += 1
                else: clone_flags["FORK_OR_OTHER"] += 1
                continue
            mu = re_clone_unfin.match(line)
            if mu:
                pending_clone[mu.group(1)] = mu.group(2)
                continue
            mr = re_clone_res.match(line)
            if mr:
                ppid, cpid = mr.group(1), mr.group(2)
                parent[cpid] = ppid
                args = pending_clone.pop(ppid, "")
                if "CLONE_VFORK" in args: clone_flags["CLONE_VFORK"] += 1
                elif "CLONE_VM" in args: clone_flags["CLONE_VM_OTHER"] += 1
                else: clone_flags["FORK_OR_OTHER"] += 1
                continue

            # Waits
            mw = re_wait.match(line)
            if mw:
                wait_args[f"{mw.group(2)}({mw.group(3).strip()})"] += 1

            # Execve (complete, unfinished, resumed)
            me = re_exec_full.match(line)
            if me and me.group(4) == "0":
                execs[me.group(1)].append((me.group(2), me.group(3)))
                continue
            meu = re_exec_unfin.match(line)
            if meu:
                pending_exec[meu.group(1)] = (meu.group(2), meu.group(3))
                continue
            mer = re_exec_res.match(line)
            if mer:
                pid, rc = mer.group(1), mer.group(2)
                pe = pending_exec.pop(pid, None)
                if pe is not None and rc == "0":
                    execs[pid].append(pe)
                continue

    def is_shell(exe):
        return exe is not None and (exe.endswith("/sh") or exe.endswith("/bash") or exe.endswith("/dash"))

    direct_cc = 0
    via_sh_cc = 0
    other_parent_cc = 0
    sh_execs = 0
    total_execs = 0
    sh_samples = []
    direct_samples = []

    for pid, elist in execs.items():
        for idx, (exe, argv_s) in enumerate(elist):
            total_execs += 1
            if is_shell(exe):
                sh_execs += 1
            if cc_match in exe:
                prev_self = elist[idx - 1][0] if idx > 0 else None
                par = parent.get(pid)
                par_exe = execs[par][-1][0] if (par and par in execs and execs[par]) else None
                # Also walk up to check if parent or self was /bin/sh
                if is_shell(prev_self) or is_shell(par_exe):
                    via_sh_cc += 1
                    if len(sh_samples) < 3:
                        sh_samples.append(f"pid={pid} prev={prev_self} par={par_exe} argv={argv_s[:150]}")
                elif par_exe and (par_exe.endswith("/make") or par_exe.endswith("/ninja")):
                    direct_cc += 1
                    if len(direct_samples) < 3:
                        direct_samples.append(f"pid={pid} par={par_exe} argv={argv_s[:150]}")
                else:
                    other_parent_cc += 1
                    if len(sh_samples) < 3:
                        sh_samples.append(f"OTHER pid={pid} prev={prev_self} par={par_exe} argv={argv_s[:150]}")

    tot_cc = direct_cc + via_sh_cc + other_parent_cc
    pct_direct = (100.0 * direct_cc / tot_cc) if tot_cc else 0.0
    pct_sh = (100.0 * via_sh_cc / tot_cc) if tot_cc else 0.0
    print(f"TRACE_SUMMARY\tfile={path}\ttotal_execs={total_execs}\tsh_execs={sh_execs}\tcc_total={tot_cc}\tcc_direct={direct_cc}\tcc_via_sh={via_sh_cc}\tcc_other={other_parent_cc}\tpct_direct={pct_direct:.2f}\tpct_via_sh={pct_sh:.2f}")
    print(f"  CLONE_FLAGS: {dict(clone_flags)}")
    print(f"  POSIX: pipe2={pipe_calls} dup2={dup2_calls} setpgid={pgid_calls} rt_sigprocmask={sigmask_calls} ppoll={ppoll_calls}")
    print(f"  WAITS: {wait_args.most_common(5)}")
    for s in direct_samples:
        print(f"  SAMPLE_DIRECT: {s}")
    for s in sh_samples:
        print(f"  SAMPLE_SH: {s}")

if __name__ == "__main__":
    parse_trace(sys.argv[1], sys.argv[2])
