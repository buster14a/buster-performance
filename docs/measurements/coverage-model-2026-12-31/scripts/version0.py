#!/usr/bin/env python3
"""version0.py run OUT [JOBS]: PROTOCOL.md, B3. Today's tools on R1, R2 and R3, five seeds of 30 CPU minutes each, a fifth for each tool.

OUT/REV/SEED/SHARE has finds.jsonl (a find a line, with its program) and done.json (CPU seconds, programs, chunks). A share that is done
isn't run again. CPU time is that of the share's own children: each share runs in a process of its own, with one job.

Needs build-rev.sh's drivers of the three revisions, the tools of H in $COV/tools, and the fuzz targets in $COV/fuzz."""
import concurrent.futures
import hashlib
import json
import os
import pathlib
import re
import resource
import shutil
import subprocess
import sys
import time

COV = pathlib.Path(os.environ.get("COV", "/dev/shm/cov"))
TOOLS = COV / "tools"
REVISIONS = {1: "07992c42", 2: "703deb72", 3: "a59d6f22"}
SEEDS = (1, 2, 3, 4, 5)
SHARES = [("gen", mode, driver, 60) for mode in ("init", "expr", "wide") for driver in ("cc", "opt")]
SHARES += [("calls", config, "both", 120) for config in ("base", "v3", "v4")]
SHARES += [("tokfuzz", "values", "both", 360), ("csmith", "programs", "both", 360), ("fuzz", "cc", "cc", 360)]


def spent():
    use = resource.getrusage(resource.RUSAGE_CHILDREN)
    return use.ru_utime + use.ru_stime


def call(command, limit=900):
    try:
        done = subprocess.run([str(c) for c in command], capture_output=True, text=True, errors="replace", timeout=limit)
        return done.returncode, done.stdout, done.stderr
    except subprocess.TimeoutExpired as late:
        return 124, (late.stdout or b"").decode(errors="replace") if isinstance(late.stdout, bytes) else late.stdout or "", "out of time"


def fixtures(rev, suffixes, values_only):
    src = COV / ("src-" + rev)
    root = src / "tests/wavefront" if (src / "tests/wavefront").is_dir() else src / "src/samples/compiler"
    if values_only:
        root = root / "values"
    return sorted(p for p in root.rglob("*") if p.is_file() and p.suffix in suffixes)


class Share:
    def __init__(self, out, number, seed, share):
        self.tool, self.mode, self.driver, self.budget = share
        self.number, self.seed, self.rev = number, seed, REVISIONS[number]
        self.dir = out / self.rev / str(seed) / ("%s-%s-%s" % (self.tool, self.mode, self.driver))
        self.bin = COV / "bin" / self.rev
        self.finds, self.programs, self.chunks, self.notes = [], 0, 0, []

    def find(self, case, result, reason, program):
        self.finds.append(dict(revision=self.rev, seed=self.seed, tool=self.tool, mode=self.mode, driver=self.driver, case=str(case), result=result, reason=reason, program=program, cpu=round(spent() - self.start, 2)))

    def run(self):
        done = self.dir / "done.json"
        if done.exists():
            return "had %s" % self.dir
        shutil.rmtree(self.dir, ignore_errors=True)
        self.dir.mkdir(parents=True)
        self.start = spent()
        began = time.time()
        while spent() - self.start < self.budget:
            getattr(self, self.tool)()
            self.chunks += 1
        with open(self.dir / "finds.jsonl", "w") as f:
            for one in self.finds:
                f.write(json.dumps(one) + "\n")
        record = dict(revision=self.rev, seed=self.seed, share="%s-%s-%s" % (self.tool, self.mode, self.driver), cpu=round(spent() - self.start, 1), wall=round(time.time() - began, 1), programs=self.programs, chunks=self.chunks, finds=len(self.finds), notes=self.notes[:20])
        done.write_text(json.dumps(record))
        return json.dumps(record)

    def cases(self, size):
        first = 100000000 * self.number + 10000000 * self.seed + 1 + self.chunks * size
        return first, first + size - 1

    def gen(self):
        first, last = self.cases(400 if self.mode == "wide" else 1000)
        arguments = [TOOLS / "wf_gen", "run", "--mode", self.mode, "--cases", "%d..%d" % (first, last), "--wf-cc", self.bin / self.driver, "--no-shrink", "--jobs", "1"]
        if self.driver == "opt":
            arguments += ["--wf-arg", "-O2"]
        status, out, err = call(arguments)
        lines = out.splitlines()
        for i, line in enumerate(lines):
            m = re.match(r"(init|expr|wide)\t(\d+)\t(\w+)\t(\S+)$", line)
            if m:
                self.find(m.group(4), m.group(3), lines[i + 1].strip() if i + 1 < len(lines) else "", lines[i + 2].strip() if i + 2 < len(lines) else "")
        m = re.search(r"under test completed", out)
        self.programs += last - first + 1
        if not m:
            self.notes.append("cases %d..%d: status %d: %s" % (first, last, status, err[-200:]))

    def calls(self):
        first, last = self.cases(100)
        status, out, err = call([TOOLS / "wf_calls", "run", "--config", self.mode, "--cases", "%d..%d" % (first, last), "--cc", self.bin / "cc", "--opt", self.bin / "opt", "--no-shrink", "--jobs", "1"])
        blocks = re.split(r"(?m)^(?=(?:base|v3|v4)\t\d+\t)", out)
        for block in blocks:
            m = re.match(r"(base|v3|v4)\t(\d+)\t(.*)\t(\S+)\n", block)
            if m:
                bad = [r for r in re.split(r"[ ,]+", m.group(3)) if r and "~" not in r]
                if bad:
                    self.find(m.group(4), " ".join(bad), " ".join(l.strip() for l in block.splitlines()[1:] if "'s " in l)[:600], block[:4000])
        self.programs += last - first + 1
        if "signatures" not in out:
            self.notes.append("cases %d..%d: status %d: %s" % (first, last, status, err[-200:]))

    def tokfuzz(self):
        if not hasattr(self, "units"):
            self.units = fixtures(self.rev, (".c",), True)
        seed = (1000 * self.number + self.seed) * 1000 + self.chunks
        where = self.dir / "work"
        status, out, err = call([TOOLS / "wf_tokfuzz", "run", "--cc", self.bin / "cc", "--opt", self.bin / "opt", "--seed", seed, "--cases", "600", "--jobs", "1", "--max-findings", "0", "--dir", where] + self.units)
        blocks = re.split(r"(?m)^(?=DIFF )", out)
        for block in blocks:
            m = re.match(r"DIFF \[([^\]]*)\] replay=(\S+)", block)
            f = re.search(r"file: (\S+)", block)
            if m and f and os.path.exists(f.group(1)):
                text = open(f.group(1), errors="replace").read()
                include = "-I%s" % pathlib.Path(self.units[0]).parent
                clang = call(["clang", "-std=gnu17", "-w", "-fsyntax-only", include, f.group(1)], 20)[0]
                gcc = call(["gcc", "-std=gnu17", "-w", "-fsyntax-only", include, f.group(1)], 20)[0]
                said = " | ".join(l.strip() for l in block.splitlines()[1:3])
                self.find(m.group(2), m.group(1), "%s | clang %s, gcc %s" % (said, "refuses" if clang else "accepts", "refuses" if gcc else "accepts"), text[:60000])
        shutil.rmtree(where, ignore_errors=True)
        m = re.search(r"cases=(\d+)", out + err)
        self.programs += int(m.group(1)) if m else 0
        if not m:
            self.notes.append("seed %d: status %d: %s" % (seed, status, err[-200:]))

    def csmith(self):
        first = 1000000 * self.number + 100000 * self.seed + 1 + self.chunks * 10
        where = self.dir / "work"
        status, out, err = call([TOOLS / "wf_opt_diff", "csmith", "--seeds", "%d..%d" % (first, first + 9), "--wf-cc", self.bin / "cc", "--wf-opt", self.bin / "opt", "--clang", "clang", "--csmith", "csmith", "--csmith-include", "/usr/include/csmith", "--allow-refusals", "--jobs", "1", "--dir", where])
        new = re.search(r"(\d+) known failures, (\d+) new", out)
        if status != 0 or not new or int(new.group(2)):
            self.find("%d..%d" % (first, first + 9), "wrong" if new and int(new.group(2)) else "run failed", (out + err)[-3000:], "")
        shutil.rmtree(where, ignore_errors=True)
        self.programs += 10

    def fuzz(self):
        corpus = self.dir / "corpus"
        if not corpus.exists():
            corpus.mkdir()
            (self.dir / "artifacts").mkdir()
            for path in fixtures(self.rev, (".c", ".h"), False):
                data = path.read_bytes()
                (corpus / hashlib.sha256(data).hexdigest()).write_bytes(data)
        left = max(5, int(self.budget - (spent() - self.start)))
        seed = 1000 * self.number + self.seed + 100000 * self.chunks
        status, out, err = call([COV / "fuzz" / self.rev, "-seed=%d" % seed, "-max_total_time=%d" % left, "-max_len=8192", "-timeout=20", "-rss_limit_mb=4096", "-artifact_prefix=%s/artifacts/" % self.dir, corpus], left + 300)
        m = re.findall(r"#(\d+)\s", err)
        self.programs += int(m[-1]) if m else 0
        for artifact in sorted((self.dir / "artifacts").iterdir()):
            where = re.search(r"SUMMARY: (.*)", err)
            self.find(artifact.name, "crash", (where.group(1) if where else err[-300:]) + " | " + " ".join(re.findall(r"#\d+ 0x\w+ in (\w+)", err)[:12]), artifact.read_bytes().decode(errors="replace")[:20000])
            artifact.unlink()
        last = re.findall(r"cov: (\d+) ft: (\d+) corp: (\d+)", err)
        if last:
            self.notes.append("cov %s ft %s corp %s" % last[-1])


def one(job):
    out, number, seed, share = job
    try:
        return Share(out, number, seed, share).run()
    except Exception as problem:  # a share that breaks is reported and left without done.json
        return "BROKEN %s %s %s: %r" % (REVISIONS[number], seed, share, problem)


def main():
    out = pathlib.Path(sys.argv[2]).resolve()
    jobs = [(out, number, seed, share) for seed in SEEDS for share in sorted(SHARES, key=lambda s: -s[3]) for number in REVISIONS]
    if os.environ.get("ONLY"):
        jobs = [j for j in jobs if re.search(os.environ["ONLY"], "%s/%d/%s-%s-%s" % (REVISIONS[j[1]], j[2], *j[3][:3]))]
    with concurrent.futures.ProcessPoolExecutor(int(sys.argv[3]) if len(sys.argv) > 3 else 4, max_tasks_per_child=1) as pool:
        for line in pool.map(one, jobs):
            print(line, flush=True)


if __name__ == "__main__":
    main()
