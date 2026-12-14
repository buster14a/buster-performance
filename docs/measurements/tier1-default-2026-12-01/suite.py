"""Measure the full kernel suite once per target, object and code placement."""
import csv
import subprocess
import sys

from measure import clang, locked, out


def addresses(exe):
    nm = subprocess.check_output(["nm", "-n", exe], text=True)
    offsets = {}
    for line in nm.splitlines():
        columns = line.split()
        if len(columns) == 3 and columns[2].startswith("k_"):
            offsets[columns[2]] = int(columns[0], 16) % 64
    return offsets


def variants():
    for pad in (0, 16, 32, 48):
        for arch in ("znver5", "x86-64"):
            builds = ["base", "head", "clang"] if pad % 32 == 0 else ["head", "base", "clang"]
            if arch == "znver5" and pad == 0:
                builds.extend(["hand-head", "hand-clang"])
            for build in builds:
                yield arch, pad, build


def executable(arch, pad, build):
    return out / f"suite-{arch}-{build}-{pad}"


def build_suite():
    subprocess.run([clang, "-O2", "-Iinputs", "-c", "suite.c", "-o", out / "suite.o"], check=True)
    for arch, pad, build in variants():
        exe = executable(arch, pad, build)
        obj = out / f"{arch}-{build}.o"
        reference = addresses(out / f"{arch}-{build}-{pad}")
        assert len(reference) == 25
        for offset in range(0, 64, 16):
            padding = (pad + offset) % 64
            subprocess.run([clang, out / "suite.o", out / f"pad{padding}.o", obj, "-o", exe, "-lm"], check=True)
            if addresses(exe) == reference:
                break
        else:
            raise RuntimeError(f"Kernel placements differ for {exe}")


def measure_suite():
    locked([sys.executable, __file__, "build"])
    with (out / "suite.tsv").open("w") as stream:
        writer = csv.writer(stream, delimiter="\t", lineterminator="\n")
        writer.writerow(["arch", "pad", "build", "kernel", "elements", "reps", "seconds",
                         "ns_per_element", "digest", "cycles_per_element", "instructions_per_element"])
        for arch, pad, build in variants():
            sample = locked([executable(arch, pad, build)], timeout=45, capture_output=True, text=True)
            rows = [line.split("\t")[1:] for line in sample.stdout.splitlines() if line.startswith("result\t")]
            assert len(rows) == len({row[0] for row in rows}) == 25
            writer.writerows([arch, pad, build, *row] for row in rows)
            stream.flush()
            print(arch, pad, build, flush=True)


if __name__ == "__main__":
    if sys.argv[1:] == ["build"]:
        build_suite()
    else:
        measure_suite()
