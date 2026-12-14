#!/usr/bin/env python3
import os, statistics, sys, time

def out_path(args):
    for i, a in enumerate(args):
        if a == "-o" and i + 1 < len(args):
            return a[2:] if len(a) > 2 else args[i + 1]
        if a.startswith("-o") and len(a) > 2:
            return a[2:]
    return None

def load_cur(list_path):
    with open(list_path) as f:
        for line in f:
            p = line.rstrip("\n").split("\t")
            if p and p[0] == "cur_ld":
                return p[1], p[2], p[3:]
    raise SystemExit(f"no cur_ld in {list_path}")

def run_one(pin, cwd, args, thp_on):
    out = out_path(args)
    if out and os.path.exists(out):
        os.unlink(out)
    old_cwd = os.getcwd()
    os.chdir(cwd)
    cmd = (["taskset", "-c", pin] if pin != "all" else []) + args
    env = os.environ.copy()
    if thp_on:
        env["BUSTER_HUGE_PAGES"] = "1"
    else:
        env.pop("BUSTER_HUGE_PAGES", None)
    devnull = os.open("/dev/null", os.O_RDWR)
    fa = [(os.POSIX_SPAWN_DUP2, devnull, 0), (os.POSIX_SPAWN_DUP2, devnull, 1), (os.POSIX_SPAWN_DUP2, devnull, 2)]
    t0 = time.monotonic_ns()
    pid = os.posix_spawnp(cmd[0], cmd, env, file_actions=fa)
    _, st, ru = os.wait4(pid, 0)
    dt_us = (time.monotonic_ns() - t0) / 1000.0
    os.close(devnull)
    os.chdir(old_cwd)
    return dt_us, ru.ru_utime * 1e6, ru.ru_stime * 1e6, ru.ru_minflt, os.waitstatus_to_exitcode(st)

def main():
    out_dir = sys.argv[1]
    warmups = int(sys.argv[2])
    rounds = int(sys.argv[3])
    inps = sys.argv[4:]
    D = os.path.expanduser("~/buster-fast-bench/4273-speed-antigravity")
    os.makedirs(out_dir, exist_ok=True)
    for inp in inps:
        pin, cwd, args = load_cur(f"{D}/lists/ab/{inp}.mt.list")
        os.makedirs(f"/dev/shm/4273-speed/{inp}", exist_ok=True)
        order = [("thp_off", False), ("thp_on", True)]
        for _ in range(warmups):
            for name, thp in order:
                _, _, _, _, code = run_one(pin, cwd, args, thp)
                if code != 0:
                    raise SystemExit(f"WARMUP FAIL {inp} {name} exit={code}")
        samples = {"thp_off": [], "thp_on": []}
        rows = ["name\tround\twall_us\tuser_us\tsys_us\tminflt\tstatus\n"]
        for r in range(rounds):
            rot = order[r % 2:] + order[:r % 2]
            for name, thp in rot:
                w, u, s, flt, code = run_one(pin, cwd, args, thp)
                if code != 0:
                    raise SystemExit(f"FAIL {inp} {name} r={r} exit={code}")
                samples[name].append((w, u, s, flt))
                rows.append(f"{name}\t{r}\t{w:.1f}\t{u:.1f}\t{s:.1f}\t{flt}\t{code}\n")
                time.sleep(0.01)
        with open(f"{out_dir}/{inp}.fresh.tsv", "w") as f:
            f.writelines(rows)
        for name, _ in order:
            wm = statistics.median(x[0] for x in samples[name]) / 1000.0
            um = statistics.median(x[1] for x in samples[name]) / 1000.0
            sm = statistics.median(x[2] for x in samples[name]) / 1000.0
            fm = int(statistics.median(x[3] for x in samples[name]))
            print(f"{inp:12s} {name:8s} med={wm:7.3f} ms (user={um:6.2f} sys={sm:6.2f} minflt={fm})")
        os.system(f"rm -rf /dev/shm/4273-speed/{inp}")

if __name__ == "__main__":
    main()
