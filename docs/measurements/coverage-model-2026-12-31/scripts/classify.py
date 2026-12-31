#!/usr/bin/env python3
"""classify.py ISSUES.json OUT.tsv: one class for each issue, by its title, with corrections made by reading (PROTOCOL.md, B1).

A classification by titles. issues/checked.tsv says how often it is wrong."""
import collections
import json
import re
import sys


def pattern(text):
    return re.compile(text, re.I)


def numbers(text):
    return {int(n) for n in text.replace(",", " ").split()}


# Corrections: issues whose title misleads the patterns below.
WRONG = numbers(
    "7146 7010 6981 6980 6793 6716 6715 6659 6643 6637 6587 6577 6576 6456 6423 6378 6326 6323 6302 6287 6266 6263 6240 6239 6216 6206 6194 6193 6165 6160 6159 6158 "
    "6157 6156 6088 6060 6056 6048 6043 6029 6024 6009 6006 5981 5976 5959 5939 5938 5913 5903 5901 5825 5794 5760 5754 5751 5741 5614 5610 5605 5602 5597 5595 5587 5578 "
    "5571 5531 5527 5501 5495 5480 5451 5449 5448 5430 5421 5376 5374 5345 5343 5332 5331 5328 5326 5317 5312 5301 5293 6251 6255 6257 6260 6261 5853 5852 5615 5611")
LIMIT = numbers(
    "6968 6967 6966 6595 6592 6591 6590 6589 6588 6585 6584 6582 6580 6594 6596 6599 6597 6575 5437 5378 5375 5372 5330 5453 5315 6254 6179 6396 6175 5971 6105 6078 "
    "6077 5607 5606 5418 5373 5329 6956 6040")
MESSAGE = numbers("6731 6724 6723 6533 6190")
GAP = numbers("6957 6882 6878 6854 6764 6741 6740 6763 6766 6767 6768 6769 6770 6771 6772 6773 6765 6739")
MISSED = numbers("7047 7042 7035 6301 5830 6600 6538")
FALLBACK = numbers("6871 6593 6919 6352")
WORK = numbers(
    "6775 6427 5826 5737 5728 5724 5723 5717 5446 5443 5423 5394 5371 5358 5353 5351 5348 5341 5337 5322 5321 5320 5314 5313 5307 5306 5305 5304 5302 5300 6908 5747 5744"
) | set(range(5213, 5300))
TOOLS = numbers("6855 6528 6428 6145 5549 5396 5392 5390 5389 5386 5363 5362 5361 7067 6923 6892 6875 6818 6680 6744")

tools = pattern(
    r"^(CI\b|Nightly|Merge queue|Developer tools|Review tools|Agent sessions|AGENTS|Tests?\b|Build\b|build\.sh|Building|Benchmark builds|Reference benchmark|Style checker|"
    r"test-profile|wf_gates|wf_bench|wf_equiv|Port the|Measure how|Design: run Buster tooling|fetch-|A harness)|module check|module hooks|wf_bench|wavefront gates|tests: a fuzzer")
linker = pattern(r"\blinker|buster-ld|link-foreign|inflate\b|test-foreign|\bld\.lld")
plan = pattern(
    r"^(Host \d|Buster language|The Buster language|One-process|Whole builds|Modules, |C\+\+ (and Rust|front end)|Q\d\d|Correctness architecture|Runtime dispatch|"
    r"Wavefront battletesting|Design )|tracker|SPMD|buster-ispc|scoreboard|\(design|the design, its|inventory and verification|one implementation for each rule|"
    r"debug information for|two-copy debug engine|unwinding at every")
study = pattern(
    r"\b0C\b|quadratic|census|mispredict|page fault|huge page|\bL1I|cycles?\b|cold compile|faster|slower|compile time|M cyc|costs? (sqlite3|a |0|up)|budget|of -O2.s time|"
    r"time clearing|instructions of sqlite|walks? (its|every)|scans?\b.*(every|per)|insertion-sort|rescans|rewrites every|lowered twice|quadratically|exponential|"
    r"batch\'?s? (header|mode)|memory design|frontier|workers? inside|across cores|fixed snapshot|dispatch skeleton|pass boundaries|bytes loaded|spelled literal|"
    r"copies globals already|arena")
linker_work = pattern(
    r"design|lanes|daemon: (patch|most)|rerun|merge (string|SHF)|pool CIE|GDB index|--icf|CREL|build-id|AArch64|mold|last 11%|clears")
optimizer = pattern(r"\bOpt\b|Optimizing path|K-(Match|RA|LiveDCE)")
fallback = pattern(
    r"-O0.s code|falls? back|fallback|refuses every unit|take -O0|forces? -O0|Opt refuses|strict optimization refuses|--opt-strict|rejects every unit")
optimizer_wrong = pattern(
    r"exit 0|wrong (code|value|arm|machine|or|condition)|loses|lost|overwrites|corrupt|misreads|clears its|ignores `struct|crash|refuses a|refuses functions|fails|"
    r"drops fdiv|sets FE_|rejects pointer|store 2|overflows|gets? 8 bytes|does not link|doesn.t link|no `lock`|verif|every-fault|reads a `float`|interpreter")
silent = pattern(
    r"exit 0|silently|wrong|miscompil|instead of|garbage|crash|segfault|is \S+, not|loses?\b|drops?\b|ignore[sd]?\b|overwrit|corrupt|lost\b|"
    r"reads? (past|a |the wrong|one)|never terminates|not (applied|converted|promoted)|does not convert|don.t convert|has type|leaks|changes the calling|"
    r"passes (a|the)|mislays|misreads|clears its neigh")
accepted = pattern(
    r"accepts?\b|accepted|without a (message|diagnostic)|undiagnosed|diagnos|compile[s]? with exit 0|invalid|skips required|erases a negative|"
    r"treats storage as proof|needs one (conversion|declaration)|shares the statement walk|loses source order|computes member offsets|lets invalid")
refused = pattern(
    r"refus|reject|lacks?\b|cannot\b|can.t\b|missing|support|implement|unknown builtin|fails? (at|in)|is not implemented|not predefined|treats C23|"
    r"reports? (zero|C11)|does not|doesn.t|no `|add the|give __builtin|retain")
extension = pattern(
    r"builtin|intrinsic|attribute|__attribute__|\b_?mm(256|512)?_|SSE|AVX|BMI|PCLMUL|C23|#embed|pragma|\basm\b|assembly|-f[a-z]|-m[a-z]|GNU|Clang.s|__has_|"
    r"_Float16|bf16|vector|C2y|tgmath|unwind_word|__alignof\b|C90")
starts_with_gap = pattern(r"^Wavefront( C)? (rejects|lacks|cannot|is missing)")

RESULT = "wrong result"
OPT = "optimizer wrong or crashing"
ACCEPTED = "invalid accepted"
REFUSED = "valid C17 refused"
LIMITS = "limit, crash or superlinear"
TEXT = "message or line"
LINK = "linker defect"
GAPS = "gap: extension, builtin, flag, C23"
MISS = "missed optimization"
FALLS = "optimizer falls back to -O0"
PLANNED = "planned work or study"
CI = "tests, CI, tools"
OTHER = "other"


def classify(number, title):
    for listed, name in ((TOOLS, CI), (WORK, PLANNED), (LIMIT, LIMITS), (MESSAGE, TEXT), (MISSED, MISS), (FALLBACK, FALLS), (GAP, GAPS), (WRONG, RESULT)):
        if number in listed:
            return name
    if tools.search(title):
        return CI
    if linker.search(title):
        return PLANNED if study.search(title) or linker_work.search(title) else LINK
    if plan.search(title):
        return PLANNED
    if optimizer.search(title):
        if fallback.search(title):
            return FALLS
        if optimizer_wrong.search(title):
            return OPT
        return PLANNED if study.search(title) and not title.startswith("Wavefront Opt: ") else MISS
    if refused.search(title) and extension.search(title) and not silent.search(title):
        return GAPS
    if starts_with_gap.search(title):
        return GAPS
    if accepted.search(title) and not pattern(r"valid C|is refused|are refused|refuses valid|rejects invalid").search(title):
        return ACCEPTED
    if silent.search(title):
        return RESULT
    if study.search(title):
        return PLANNED
    return REFUSED if refused.search(title) else OTHER


def main():
    issues = json.load(open(sys.argv[1]))
    count = collections.Counter()
    still_open = collections.Counter()
    with open(sys.argv[2], "w") as out:
        out.write("number\tcreated\tstate\tclass\ttitle\n")
        for issue in issues:
            name = classify(issue["number"], issue["title"])
            count[name] += 1
            still_open[name] += issue["state"] == "open"
            out.write("%d\t%s\t%s\t%s\t%s\n" % (issue["number"], issue["created_at"][:10], issue["state"], name, issue["title"].replace("\t", " ")))
    for name, n in count.most_common():
        print("%5d %5d  %s" % (n, still_open[name], name))
    print("%5d %5d  all" % (sum(count.values()), sum(still_open.values())))


if __name__ == "__main__":
    main()
