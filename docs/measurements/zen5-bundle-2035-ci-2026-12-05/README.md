# Benchpress runner-hook accounting for #2035

This record uses the existing runner hooks' acquisition and release lines to
measure lock occupation. GitHub Actions step times have whole-second
resolution and identify the phases within each job. Preparation and native
correctness are measured separately from the benchmark blocks. The manual
qualification covers 200 compiler cases and the oracle's version and pragma
cases. [Manual qualification and raw observations](../zen5-bundle-2035-2026-12-02/)

## Nightly reference

The December 5 snapshot preparation at
`8ebde6365bbff4d62e38be1996b6e87b2ec5bd7d` passed on the host-built path.
Its runner hook held the lock for **386.513 seconds**. The build barrier took
128 seconds, corpus and source fixture acquisition took 3 seconds, and
native correctness took 239 seconds. The preparation job completed before
the separately scheduled measurement blocks. The full run failed in some
of those subsequent blocks. [Nightly preparation job](https://github.com/buster14a/buster/actions/runs/47458557295/job/145478359460)

The raw inputs are the [runner-hook lines](nightly-baseline-hooks.log) and
the [job's Actions step records](nightly-baseline-job.json).

## Matched pilot

The two explicit dispatches use the same head
`ad001bd16cfff0976cab4606b27a4a2a14103324` and protected-main base
`e4cb8961a46ac274f9b52775393eaaa8fcc2889e`, with separate campaign IDs. The
host-built run uses `measurement_bundle=host` and the candidate uses
`measurement_bundle=bundle`. [Host dispatch](https://github.com/buster14a/buster/actions/runs/47517608904) · [Bundle dispatch](https://github.com/buster14a/buster/actions/runs/47517611864)

The host-built pilot sealed the campaign after passing the full native
correctness inventory. The build step took 129 seconds, including 124.456
seconds in the build barrier, and correctness took 244 seconds. The runner
hooks recorded **389.937 seconds** under lock. [Host pilot job](https://github.com/buster14a/buster/actions/runs/47517608904/job/145679816413) · [Runner-hook excerpt](pilot-host-hooks.log)

The host pilot's subsequent backend measurement block failed with supervisor
status 125. The remaining host pilot blocks were cancelled after retaining
the preparation record so the shared runner could serve queued work. These
records compare the preparation jobs and native correctness. [Backend block](https://github.com/buster14a/buster/actions/runs/47517608904/job/145683867940)

The paired hosted build barrier took **670.726 seconds**. The producer's
prepare-and-pack step took **867 seconds**, and the artifact upload took
8 seconds by GitHub's step timestamps. The published ZIP was 1,226,227,661
bytes. These stages ran on a hosted runner before the native dependency
could request Benchpress. [Producer log excerpt](pilot-hosted-producer.log) · [Job step records](pilot-hosted-producer-job.json)

The first bundle job downloaded the ZIP in 17 seconds and verified it before
attempting to attach the base source. Git's shared clone could not resolve the
comparison commit after the shallow checkout fetched it into `FETCH_HEAD`.
The job failed before native correctness and released the lock after **109.599
seconds**. The shallow-fetch fixture reproduces the conditions and exercises
the fix, which attaches a worktree directly to the fetched object store.
[Failed job](https://github.com/buster14a/buster/actions/runs/47517611864/job/145679589964) · [Runner-hook excerpt](pilot-bundle-initial-hooks.log)

The retry uses the same head, base and artifact. Its hosted admission step
checks the prior run's successful full correctness verdicts, including SQLite
and fuzzing, and the original ZIP digest. The retry changes the installer to
`7b3b32b0f21a84df1378b9f8b965301028cd1d5f` and retains the original native
correctness command and the same runner hooks. It checks out a separate copy
of the installer and seals preparation only. [Retry dispatch](https://github.com/buster14a/buster/actions/runs/47522344103)

The retry verified the published archive, attached its base, and passed the
capability checks, table baking and initial source parse. Transfer took 21
seconds. The installer reported 80 seconds to verify and 10 seconds to
activate, including 4 seconds for baking and table checks. The full native
inventory passed 171 of 172 commands. Unity fixture ownership failed because
it needs the producer's Ninja dependency graph. This trial held the lock for
**371.826 seconds** and ended before sealing preparation. The fix runs the same
ownership check on the original hosted build graph and includes its result in
the verified bundle. [Retry job](https://github.com/buster14a/buster/actions/runs/47522344103/job/145681300537) · [Raw hook and phase records](pilot-bundle-retry-hooks.log)

## Ownership correction and third native attempt

The corrected bundle at `fde23e8499a2380dad4c977232e5ed3e1a4440ab` used the
same compiler sources and comparison base. Both ownership checks passed on
their hosted build trees. The hosted verifier checked the relocated archive
and both records. The paired build barrier took 652.062 seconds, and the
published ZIP was 1,226,293,116 bytes. [Corrected build](https://github.com/buster14a/buster/actions/runs/47526497246) · [Raw producer log](pilot-ownership-producer.log)

The hosted admission step verified the unchanged compiler inputs, executable
test inventory, earlier full hosted verdicts and new archive. Benchpress
downloaded the ZIP in 22 seconds. The runner then reported `No space left on
device` while writing its own worker log, during installation. GitHub has no
job log or runner release marker for this attempt. Lock occupation and the
corrected artifact's native verdict remain unmeasured for this replay.
[Native replay](https://github.com/buster14a/buster/actions/runs/47528220160/job/145699588103) · [Runner failure annotation](pilot-ownership-replay-failure.json)

## Capacity checks and streamed installation

The next replay measured the compressed bundle at 1,226,292,184 bytes and the
unpacked tar at 4,766,955,520 bytes on a hosted runner. Benchpress had
5,180,272,640 bytes available. It released the lock after 0.155 seconds and
never checked out the source or downloaded the bundle. This replay used the
first capacity guard, with 11,028,638,680 bytes required for the compressed
archive, temporary tar, extraction and headroom.
[Capacity replay](https://github.com/buster14a/buster/actions/runs/47530557047/job/145706761409) · [Raw runner-hook excerpt](pilot-capacity-hooks.log)

The rollout branch checks free space before download, expansion and activation.
It retires download parts as it appends them. The updated installer validates
the entire archive as a stream before extracting it in a second pass. This
eliminates the 4,766,955,520-byte temporary tar for this artifact. The small
archive fixtures exercise a short stream, trailing data, invalid tar entries
and a full volume.

---
Agent session: 6b13fa0a-9604-83eb-acd8-d19fb054d049 (OpenAI Codex session ID; no share URL is exposed)
Model: OpenAI / GPT-6 (Codex)
