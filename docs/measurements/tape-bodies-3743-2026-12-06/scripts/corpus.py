#!/usr/bin/env python3
"""corpus.py COMPILER ROOT OUT MODE...: every .c file under ROOT compiled by the tape path with BUSTER_STUDY unset and
in each MODE, from its own directory; a line a file and mode whose object isn't the unset compile's, and the totals.
Files the unset compile doesn't write by the tape path are counted and left out."""
import hashlib
import os
import subprocess
import sys
from multiprocessing import Pool

compiler, root, out = sys.argv[1], sys.argv[2], sys.argv[3]
modes = sys.argv[4:]


def compile_one(path, mode, tag):
    directory, name = os.path.split(path)
    obj = os.path.join(out, tag + ".o")
    bails = os.path.join(out, tag + ".bails")
    for leftover in (obj, bails):
        if os.path.exists(leftover):
            os.remove(leftover)
    env = dict(os.environ)
    env.pop("BUSTER_STUDY", None)
    env.pop("SOURCE_DATE_EPOCH", None)
    env["BUSTER_TEST_TAPE_BAILS"] = bails
    if mode is not None:
        env["BUSTER_STUDY"] = mode
    try:
        status = subprocess.run([compiler, "--tape", "-c", name, "-o", obj], cwd=directory, env=env, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, timeout=20).returncode
    except subprocess.TimeoutExpired:
        status = -1
    data = open(obj, "rb").read() if os.path.exists(obj) else b""
    reason = open(bails).read().strip() if os.path.exists(bails) else ""
    return status, data, reason


def check(job):
    index, path = job
    tag = f"w{os.getpid()}"
    status, base, reason = compile_one(path, None, tag)
    if status != 0 or b"buster tape" not in base or reason:
        return path, "not-tape", []
    functions = base.count(b"\x00")  # unused; the body count comes from the mode's own line below
    differences = []
    for mode in modes:
        for attempt in range(3):
            status, base, reason = compile_one(path, None, tag)
            mode_status, data, mode_reason = compile_one(path, mode, tag)
            if mode_status == status and data == base:
                break
        else:
            differences.append((mode, mode_status, mode_reason if mode_reason else ("object differs" if data else "no object")))
    return path, "tape", differences


if __name__ == "__main__":
    os.makedirs(out, exist_ok=True)
    paths = sorted(os.path.join(directory, name) for directory, _, names in os.walk(root) for name in names if name.endswith(".c"))
    with Pool(4) as pool:
        results = pool.map(check, list(enumerate(paths)), chunksize=16)
    tape = [result for result in results if result[1] == "tape"]
    differing = [result for result in tape if result[2]]
    print(f"files {len(paths)}; written by the tape path with the study off {len(tape)}; of those, a mode differs in {len(differing)}")
    reasons = {}
    for path, _, differences in differing:
        for mode, status, reason in differences:
            reasons.setdefault((mode, reason), []).append(path)
    for (mode, reason), files in sorted(reasons.items(), key=lambda item: -len(item[1])):
        print(f"{len(files):5d}  {mode}  {reason}")
        for path in files[:6]:
            print(f"         {os.path.relpath(path, root)}")
