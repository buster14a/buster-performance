#!/usr/bin/env python3
"""run-programs.py OUT.tsv REV... [-- ISSUE...]: runs development/programs/*.sh on the drivers that build-rev.sh made for each revision.

A script's `# on:` line names what it is run with: cc (buster-cc), O1, O2, Os (buster-opt at that level) and ld (buster-ld).
ON="cc O2" in the environment runs the compiler's scripts with those configurations instead. OUT gets a line for each script, configuration and revision: right, wrong or unsure, and what the script saw."""
import concurrent.futures
import os
import pathlib
import re
import shutil
import subprocess
import sys
import tempfile

here = pathlib.Path(__file__).resolve().parent.parent / "development"
cov = pathlib.Path(os.environ.get("COV", "/dev/shm/cov"))
WORDS = {0: "right", 1: "wrong", 2: "unsure"}


def optimizes(rev):
    """The older drivers optimize only with --wf-opt."""
    help_text = subprocess.run(["git", "-C", os.environ.get("BUSTER", "/home/user/buster"), "ls-tree", "--name-only", rev, "tools/wavefront/"], capture_output=True, text=True).stdout
    return "--wf-opt " if help_text.strip() else ""


def run(job):
    script, on, rev = job
    binary = cov / "bin" / rev
    env = dict(os.environ, LIB=str(here / "lib.sh"), CLANG="clang", GCC="gcc", LD=str(binary / "ld"), CC_OLD=str(binary / "cc"))
    env["T"] = str(binary / "cc") if on in ("cc", "ld") else "%s %s-%s" % (binary / "opt", optimizes(rev), on)
    where = tempfile.mkdtemp(prefix="cov-", dir="/dev/shm")
    try:
        done = subprocess.run(["bash", str(script)], cwd=where, env=env, capture_output=True, text=True, timeout=300, errors="replace")
        lines = [l for l in done.stdout.splitlines() if re.match(r"(right|wrong|unsure): ", l)]
        word = WORDS.get(done.returncode, "unsure")
        text = lines[-1].split(": ", 1)[1] if lines else "no verdict, status %d: %s" % (done.returncode, (done.stderr or done.stdout).strip().replace("\n", " ")[:160])
        if not lines:
            word = "unsure"
    except subprocess.TimeoutExpired:
        word, text = "unsure", "the script ran out of time"
    finally:
        shutil.rmtree(where, ignore_errors=True)
    return "\t".join((script.stem, on, rev, word, re.sub(r"\s+", " ", text)[:240]))


def main():
    arguments = sys.argv[2:]
    only = None
    if "--" in arguments:
        cut = arguments.index("--")
        arguments, only = arguments[:cut], set(arguments[cut + 1:])
    jobs = []
    for script in sorted((here / "programs").glob("*.sh")):
        if only is None or script.stem in only:
            found = re.search(r"^# on: (.*)$", script.read_text(), re.M)
            for on in (os.environ["ON"].split() if "ON" in os.environ and found and found.group(1) != "ld" else found.group(1).split() if found else ["cc"]):
                jobs += [(script, on, rev) for rev in arguments]
    with concurrent.futures.ThreadPoolExecutor(int(os.environ.get("JOBS", "4"))) as pool:
        lines = list(pool.map(run, jobs))
    with open(sys.argv[1], "w") as out:
        out.write("issue\ton\trevision\tverdict\tsaw\n" + "\n".join(lines) + "\n")
    for line in lines:
        print(line)


if __name__ == "__main__":
    main()
