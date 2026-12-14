# segfuncs.py COMPILER SOURCE_DIRECTORY < `perf script -F ip,sym` of ev4's recording: the readers' samples of each
# case, the cases separated by 15 or more samples in a row of the code that makes or finds a case's input, each case's
# samples by the function of import.c that the sample's innermost source line is in.
import collections
import os
import re
import subprocess
import sys

compiler = sys.argv[1]
directory = sys.argv[2]
reader = re.compile(r"^(import_object|import_object_vector|import_vector_[a-z_0-9]*|import_store[0-9a-z_]*|import_load[0-9a-z_]*|link_transpose_words)$")
maker = re.compile(r"^(import_benchmark_program|object_build|link_program_[a-z_]*|x86_encode_16|build_mode_templates|runtime_import_kind|import_archive_members|import_library)$")
segments = []
current = []
gap = 0
for line in sys.stdin:
    parts = line.split()
    if len(parts) < 2:
        continue
    if reader.match(parts[1]):
        current.append(parts[0])
        gap = 0
    elif maker.match(parts[1]):
        gap += 1
        if gap == 15 and current:
            segments.append(current)
            current = []
if current:
    segments.append(current)
addresses = sorted({a for s in segments for a in s})
where = subprocess.run(["llvm-addr2line", "-e", compiler] + addresses, capture_output=True, text=True).stdout.split("\n")
place = dict(zip(addresses, where))
starts = {}

def functions(name):
    if name not in starts:
        found = []
        try:
            with open(os.path.join(directory, name), errors="replace") as source:
                for number, text in enumerate(source, 1):
                    match = re.match(r"^(?:static |BUSTER_[A-Z_]+ )+.*?\b([a-z_0-9]+)\(", text)
                    if match and not text.rstrip().endswith(";"):
                        found.append((number, match.group(1)))
        except OSError:
            pass
        starts[name] = found
    return starts[name]

def function(address):
    path, _, number = place.get(address, "?:0").rpartition(":")
    name = os.path.basename(path)
    result = name + ":?"
    if number.isdigit():
        for start, candidate in functions(name):
            if start <= int(number):
                result = candidate
            else:
                break
    return result

for index, segment in enumerate(segments):
    if len(segment) < 100:
        continue
    totals = collections.Counter(function(a) for a in segment)
    print("segment", index, "samples", len(segment), " ".join("%s=%d" % item for item in totals.most_common(16)))
