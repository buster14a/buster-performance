# Warm attested declarations on a Ryzen 7 9700X

The acceptance limit in [buster#2769](https://github.com/buster14a/buster/issues/2769) is 1.15% of user cycles, half the approximately 2.3% reported on revision `2909b2c`. With [buster#4145](https://github.com/buster14a/buster/pull/4145), a warm compile of `sqlite3.c` reuses file-scope lists, function-body name summaries and the token contribution to declaration hashes. Both measured recipes meet the limit, including record validation. The current corpus produces 716,136 tokens, with 109,692 outside function definitions.

| SQLite compile | Revision | User-cycle samples | Pass samples | Pass share | All attestation and hash symbols |
| --- | --- | ---: | ---: | ---: | ---: |
| Issue flags | Base | 348,755 | 4,839 | 1.388% | 1.489% |
| Issue flags | PR | 345,089 | 2,930 | 0.849% | 0.948% |
| Frozen headers | Base | 339,986 | 4,702 | 1.383% | 1.475% |
| Frozen headers | PR | 342,551 | 2,898 | 0.846% | 0.942% |

Median counters for one full compile, five observations per cell.

| SQLite compile | Revision | Attestation | User cycles | User instructions | Page faults |
| --- | --- | --- | ---: | ---: | ---: |
| Issue flags | Base | Warm | 561,215,650 | 1,277,072,579 | 5,838 |
| Issue flags | Base | Off | 568,536,517 | 1,272,946,694 | 4,681 |
| Issue flags | PR | Warm | 554,289,920 | 1,267,507,746 | 5,805 |
| Issue flags | PR | Off | 569,461,770 | 1,272,946,514 | 4,682 |
| Frozen headers | Base | Warm | 559,346,904 | 1,277,187,563 | 5,850 |
| Frozen headers | Base | Off | 556,432,411 | 1,233,384,282 | 4,695 |
| Frozen headers | PR | Warm | 553,090,105 | 1,267,622,750 | 5,818 |
| Frozen headers | PR | Off | 553,907,373 | 1,233,384,216 | 4,696 |

## Output equivalence

Within each native recipe, the base and PR produced identical objects, diagnostics and stdout for cold, warm and disabled attestation. [All 36 checksums](results/sqlite-equivalence.sha256)

The workspace comparisons also covered SQLite with debug info and with attestation verification. Both matched base compiled with attestation disabled. Four simultaneous cold writers and recovery from same-length checksum corruption produced identical objects. Using the default driver, removing the memo option entirely can choose a different ELF writer on both revisions. The disabled comparisons retained that option or explicitly selected `--no-direct` so they exercised the same writer. [Debug objects](results/workspace-sqlite-debug.txt) · [Verification objects](results/workspace-sqlite-verify.txt)

All 1,336 published musl objects matched base with attestation disabled. Stdout and the entire 241,212-byte diagnostic stream matched. The attestation suite passed all 38 checks on both the workspace and benchmark host. The workspace translation-unit suite passed all 2,357 checks. [musl](results/musl.txt) · [Attestation](results/final-checker.log) · [Translation units](results/workspace-units.txt)

## Inputs and method

Both binaries were Release builds on benchpress using the repository’s pinned Clang 23.1.4 toolchain and native host target. Base was `e4cb8961a46ac274f9b52775393eaaa8fcc2889e`, and head was `0b1c13dd58bb6188c0ae3d6e90ae76c5f20f85b0`. The SQLite source in the installed corpus had SHA-256 `0a409f1633283fa31a9126b11fbfd64a1991c5d30defad07e5745d4667f5e23d`.

The original recipe uses the host’s system headers and the issue’s four SQLite defines. The additional recipe uses the frozen headers and driver flags of the #3985 comparison. Each arm created its own fresh memo. The verification compared cold, warm and disabled objects, diagnostics and stdout. The original recipe keeps the memo option present when turning attestation off so the default driver uses the same writer. The frozen-header recipe selects that writer explicitly with `--no-direct`.

Each paired round took the 9700X lock separately and alternated the order of the two arms. Each compile ran on CPU 2 with ASLR disabled. The stat run collected user cycles, user instructions and page faults on one warm and one disabled compile. The profile sampled 18 warm compiles at a fixed period of 150,000 user cycles, counting samples whose command was `compiler`. Percentages use pooled sample counts within each recipe and arm.

The pass total includes listing, token and literal hashing, IDs, levels, pragmas, chaining, reach and marking. It includes the decision and syntax-record helpers and all samples in the reusable executable-hash routines, which charge validation to the optimization. The broader total also includes memo setup, recording a completed reading and preparing the reader’s skip bitmap. Per-symbol counts are included for every round.

The workspace attestation suite also passed with Clang address, undefined-behavior and bounds sanitizers enabled. [Sanitizer result](results/workspace-sanitizer.txt) · [Concurrent writer and recovery checksums](results/workspace-concurrent.sha256)

## Reproduction

Place the native binaries in `base/build/compiler` and `head/build/compiler` beneath a fresh benchmark directory on benchpress. Copy `scripts/native.sh` there and run the following from that directory. The script acquires the shared lock.

```bash
for headers in system pinned; do
    export HEADERS=$headers
    bash native.sh base prepare
    bash native.sh head prepare
    for round in 1 2 3 4 5; do
        bash native.sh both pair "$round"
    done
done
```

Run `python3 scripts/summarize.py` from this record to reproduce the aggregates from its checked-in counts.
