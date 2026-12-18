#!/usr/bin/env python3
"""Time make or ninja over 1,336 musl targets with optional LD_PRELOAD."""
import os, shutil, subprocess, sys, time

def main():
    if len(sys.argv) != 6:
        sys.stderr.write("usage: bench_buildtool_b2.py TOOL CPUS JOBS PRELOAD_OR_NONE TAG\n")
        return 2
    tool, cpus, jobs, pl, tag = sys.argv[1:6]
    env = os.environ.copy()
    if pl and pl != "NONE":
        env["LD_PRELOAD"] = pl
    else:
        env.pop("LD_PRELOAD", None)

    times = []
    if tool == "make":
        shm = "/dev/shm/census_5280/musl_make"
        for r in range(-1, 5):
            for d in ("obj/src", "obj/compat", "lib"):
                p = os.path.join(shm, d)
                if os.path.exists(p):
                    shutil.rmtree(p)
            t0 = time.monotonic_ns()
            subprocess.run(["taskset", "-c", cpus, "make", "-C", shm, "-s", f"-j{jobs}", "lib/libc.a"], env=env, check=True)
            dt = (time.monotonic_ns() - t0) * 1e-6
            if r >= 0:
                times.append(dt)
                print(f"SAMPLE\t{tag}\tr={r}\twall_ms={dt:.4f}", flush=True)
    elif tool == "ninja":
        shm = "/dev/shm/census_5280/musl_ninja"
        for r in range(-1, 5):
            for p in (os.path.join(shm, "obj"), os.path.join(shm, ".ninja_log"), os.path.join(shm, ".ninja_deps")):
                if os.path.isdir(p):
                    shutil.rmtree(p)
                elif os.path.exists(p):
                    os.unlink(p)
            os.makedirs(os.path.join(shm, "obj"), exist_ok=True)
            t0 = time.monotonic_ns()
            subprocess.run(["taskset", "-c", cpus, "ninja", "-C", shm, "-f", "build_wfcli.ninja", f"-j{jobs}", "--quiet"], env=env, check=True)
            dt = (time.monotonic_ns() - t0) * 1e-6
            if r >= 0:
                times.append(dt)
                print(f"SAMPLE\t{tag}\tr={r}\twall_ms={dt:.4f}", flush=True)
    else:
        return 2

    times.sort()
    print(f"SUMMARY\t{tag}\ttool={tool}\tjobs={jobs}\tmed_ms={times[len(times)//2]:.4f}\tmin_ms={times[0]:.4f}\tmax_ms={times[-1]:.4f}", flush=True)
    return 0

if __name__ == "__main__":
    sys.exit(main())
