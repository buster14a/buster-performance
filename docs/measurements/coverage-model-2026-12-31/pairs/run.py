#!/usr/bin/env python3
"""run.py OUT ID...: the pilot on pairs (PROTOCOL.md, B4). For each ID of pairs.tsv, 500 contexts on its revision and on H.

A program that the references refuse, or on which they differ, is drawn again and counted. A hit is a program on which the revision is wrong by the
references and H is right. For the two defects that are still open (H is wrong too) it is one on which both are wrong.
OUT/ID.tsv has a line for each context: the variant (a third factor: with, without), the number, what became of it, what the revision gave, and the choices.
Environment: COV, CONTEXTS (500), JOBS (3), SEED (nothing; "trial/" for the trials of the templates on H)."""
import concurrent.futures
import hashlib
import os
import pathlib
import re
import resource
import shutil
import subprocess
import sys
import tempfile
import time

here = pathlib.Path(__file__).resolve().parent
sys.path.insert(0, str(here))
sys.path.insert(0, str(here.parent / "scripts"))
sys.dont_write_bytecode = True
import contexts
import pairs

COV = pathlib.Path(os.environ.get("COV", "/dev/shm/cov"))
CONTEXTS = int(os.environ.get("CONTEXTS", "500"))
H = "00bf3038"
GCC = subprocess.run(["gcc", "-print-libgcc-file-name"], capture_output=True, text=True).stdout.strip().rsplit("/", 1)[0]
LIB = "/usr/lib/x86_64-linux-gnu"
OPEN = {"D-0109", "D-0131"}


def sh(command, where, limit=20, stdin=None):
    try:
        done = subprocess.run([str(c) for c in command], cwd=where, capture_output=True, timeout=limit)
        return done.returncode, done.stdout.decode("latin-1"), done.stderr.decode("latin-1")
    except subprocess.TimeoutExpired:
        return 124, "", "out of time"


def link(objects, out, where):
    command = ["ld.lld", "-o", out, "--dynamic-linker", "/lib64/ld-linux-x86-64.so.2", LIB + "/crt1.o", LIB + "/crti.o", GCC + "/crtbegin.o"] + objects
    return sh(command + ["-L" + GCC, "-L" + LIB, "-lm", "-latomic", "-lc", "-lgcc", "-lgcc_s", GCC + "/crtend.o", LIB + "/crtn.o"], where)


def ours(rev, on, optimizes):
    binary = COV / "bin" / rev
    return [binary / "cc"] if on == "cc" else [binary / "opt"] + (["--wf-opt"] if optimizes else []) + ["-" + on]


def undefined(obj, where):
    out = sh(["nm", "-u", obj], where)[1]
    return " ".join(sorted(w.split("@")[0] for w in re.findall(r"^\s+[Uw]\s+(\S+)", out, re.M)))


def visibility(obj, names, where):
    out = sh(["readelf", "-sW", obj], where)[1]
    return " ".join(sorted("%s:%s" % (f[7], f[5]) for f in (l.split() for l in out.splitlines()) if len(f) > 7 and f[7] in names))


def observe(case, compiler, stem, where, strict=False):
    """What a compiler makes of the case: refused, or the observation of its check."""
    obj = stem + ".o"
    status, out, err = sh(compiler + (["-std=c17", "-pedantic-errors"] if strict else []) + case.flags + ["-c", "a.c", "-o", obj], where, 10)
    if case.check == "diagnosed":
        return "message" if status not in (0, 124) and status < 124 and (out + err).strip() else "no message, status %d" % status
    if status != 0 or not (where / obj).exists():
        return "refused: status %d, %s" % (status, re.sub(r"\s+", " ", (err or out).replace("a.c", "")).strip()[:140])
    if case.check == "undefined":
        return "undefined: " + undefined(obj, where)
    if case.check == "visibility":
        return "visibility: " + visibility(obj, case.names, where)
    status, out, err = link([obj] + (["b.o"] if case.other else []), stem, where)
    if status != 0:
        return "doesn't link: " + re.sub(r"\s+", " ", err)[:140]
    status, out, err = sh(["./" + stem], where, 5)
    return "status %d: %s" % (status, out.replace("\n", "|"))


def seconds(compiler, where):
    """The least user time of three compiles."""
    best = 99.0
    for _ in range(3):
        child = subprocess.Popen([str(c) for c in compiler] + ["-c", "a.c", "-o", "t.o"], cwd=where, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
        _, _, used = os.wait4(child.pid, 0)
        child.returncode = 0
        best = min(best, used.ru_utime)
        if best > 1:
            break
    return best


def one(job):
    identity, rev, on, third, number, old = job
    variant = {None: "", True: "with", False: "without"}[third]
    context = contexts.Context("%s%s/%s/%d" % (os.environ.get("SEED", ""), identity, variant, number))
    case = pairs.PAIRS[identity](context, third)
    where = pathlib.Path(tempfile.mkdtemp(prefix="pair-", dir="/dev/shm"))
    try:
        (where / "a.c").write_text(case.text)
        for name, text in case.files.items():
            (where / name).write_text(text)
        if case.other:
            (where / "b.c").write_text(case.other)
            status, out, err = sh(["clang", "-O0", "-w", "-c", "b.c", "-o", "b.o"], where)
            if status:
                return variant, number, "refused", "clang refuses the other unit: " + err[:120], "", context.log
        strict = case.check == "diagnosed"
        seen = [observe(case, [r, "-O0", "-w"] + (["-fno-stack-protector"] if r == "gcc" else []), "by_" + r, where, strict) for r in case.references]
        if any(s.startswith(("refused", "doesn't link", "no message")) for s in seen):
            return variant, number, "refused", " / ".join(s for s in seen if s.startswith(("refused", "doesn't", "no message")))[:200], "", context.log
        if len(set(seen)) > 1:
            return variant, number, "differ", " / ".join(seen)[:200], "", context.log
        if case.check == "time":
            a, b = seconds(ours(rev, on, old), where), seconds(ours(H, on, False), where)
            slow = a > 0.2 and a > 10 * b
            return variant, number, "hit" if slow else "miss", "%.3f s and %.3f s on H" % (a, b), "", context.log
        got = observe(case, ours(rev, on, old), "ours", where)
        now = observe(case, ours(H, on, False), "now", where)
        if identity in OPEN:
            result = "hit" if got != seen[0] and now != seen[0] else "miss" if got == seen[0] else "only the revision"
        else:
            result = "miss" if got == seen[0] else "hit" if now == seen[0] else "wrong on H too"
        return variant, number, result, got[:200] if result != "miss" else "", seen[0][:200] if result != "miss" else "", context.log
    finally:
        shutil.rmtree(where, ignore_errors=True)


def main():
    out = pathlib.Path(sys.argv[1])
    out.mkdir(parents=True, exist_ok=True)
    lines = (here / "pairs.tsv").read_text().splitlines()
    head = lines[0].split("\t")
    table = {r["id"]: r for r in (dict(zip(head, l.split("\t"))) for l in lines[1:])}
    sums = {f: hashlib.sha256((here / f).read_bytes()).hexdigest()[:16] for f in ("contexts.py", "pairs.py", "run.py")}
    for identity in sys.argv[2:]:
        base, _, forced = identity.partition("@")  # control@REV:DRIVER
        row = table[base]
        rev, on = forced.split(":") if forced else (row["revision"], row["driver"])
        old = subprocess.run(["git", "-C", os.environ.get("BUSTER", "/home/user/buster"), "ls-tree", "--name-only", rev, "tools/wavefront/"], capture_output=True, text=True).stdout.strip() != ""
        rows, started = [], time.time()
        for third in (True, False) if row["third factor"] else (None,):
            good = number = 0
            with concurrent.futures.ThreadPoolExecutor(int(os.environ.get("JOBS", "3"))) as pool:
                while good < CONTEXTS and number < 4 * CONTEXTS:
                    batch = [(base, rev, on, third, n, old) for n in range(number, number + min(60, CONTEXTS - good))]
                    number += len(batch)
                    for r in pool.map(one, batch):
                        rows.append(r)
                        good += r[2] not in ("refused", "differ")
        with open(out / (identity.replace("@", "-").replace(":", "-") + ".tsv"), "w") as f:
            f.write("# %s on %s %s, %s, %d s\n" % (identity, rev, on, " ".join("%s %s" % s for s in sums.items()), time.time() - started))
            f.write("variant\tnumber\tresult\tsaw\texpected\tchoices\n")
            for v, n, result, saw, want, log in rows:
                f.write("\t".join((v, str(n), result, re.sub(r"\s+", " ", saw), re.sub(r"\s+", " ", want), re.sub(r"\s+", " ", "; ".join(log)))) + "\n")
        counts = {}
        for r in rows:
            counts[(r[0], r[2])] = counts.get((r[0], r[2]), 0) + 1
        print(identity, rev, on, " ".join("%s%s=%d" % (k[0] + ":" if k[0] else "", k[1], n) for k, n in sorted(counts.items())), "%d s" % (time.time() - started), flush=True)


if __name__ == "__main__":
    main()
