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

## Successful Benchpress replay

The streamed replay used the corrected hosted artifact and installer
`62bf6f3087b6329ca760eb0e28c1e5d048e6f04a`. The hosted preflight measured a
6,261,683,160-byte staging requirement. The runner volume had 5,549,498,368
bytes free, so this replay staged in a job-owned directory on `/tmp` after
checking available filesystem space and RAM. It removed that directory before
native correctness. The sealed runtime stayed in the runner's campaign cache.
[Replay job](https://github.com/buster14a/buster/actions/runs/47531133378/job/145708620307) · [Raw hook and phase records](pilot-streamed-hooks.log) · [Job timings](pilot-streamed-job.json)

| Preparation phase | Host-built control | Streamed bundle replay |
| --- | ---: | ---: |
| Exclusive time from runner hooks | 389.937 s | 302.890 s |
| Paired build barrier | 124.456 s on Benchpress | 652.062 s hosted |
| Artifact transfer, from Actions step times | — | 16 s |
| Archive verification and extraction | — | 17 s |
| Native activation, including 5 s for baking and table checks | — | 11 s |
| Native correctness, from Actions step times | 244 s | 243 s |

The replay held the lock for 87.047 seconds less than the control, a 22.3%
reduction in preparation occupation for this pair of runs. The native suite
ran 171 commands successfully with zero failures. It used the archived pass
for the remaining Unity ownership command, which needs the live build graph
and passed on both original hosted build trees. The replay sealed the executables
and complete case inventory. Its preparation receipt is in the Actions artifact
`campaign-prepare-1` (ID `15937543495`). The published receipt records the native
verdict and runtime digest. The comparison covers preparation and correctness.
Measurements in subsequent campaign blocks have separate holds.
[Verified preparation receipt](pilot-streamed-preparation.json)

## Replay through the shared runtime installer

The next replay used installer `7b567c5e0715c90771ffef581ce950c12b2d1e36`
with the same successful producer, archive, compiler source and base. It used
the normal runner volume for the download. The installer reported 2,973,798,400
free bytes on that volume and selected its private `/tmp` staging directory.
Transfer took 17 seconds, archive verification and extraction took 17 seconds,
and native activation took 30 seconds, including 9 seconds for baking and
table checks. The feature gate and source parse also passed.

The same native inventory then ran 556.7 seconds with 1,179.3 seconds of CPU
time. It reported 169 passes, one hosted-attested ownership skip, and failures
in two typed postorder checker shards. The runner released the lock after
631.462 seconds. This replay ended before sealing because of those checker
failures. The hook record and the separate job's step times retain the exact
result and the fixture directory names printed by the checker.
[Replay job](https://github.com/buster14a/buster/actions/runs/47533722338/job/145716666745) · [Raw hook and phase records](pilot-runtime-staging-hooks.log) · [Job timings](pilot-runtime-staging-job.json)

A host-built qualification for #2036 immediately before this replay failed the
same two checker shards. It reported the same `generic-rounding-unwinder-and-trap`
and `terminal-helper-has-no-continuation` fixtures, with wall times of 144.6 and
135.7 seconds for their shards. The bundle replay recorded 145.6 and 136.4 seconds
respectively. This reproduces the failure with both preparation paths. #4138
tracks a candidate change to the terminal-probe harness.
[Host-built job](https://github.com/buster14a/buster/actions/runs/47529108714/job/145715709821) · [Host-built failure excerpt](pilot-host-checker-failures.log) · [Harness follow-up](https://github.com/buster14a/buster/pull/4138)

A locked diagnostic then verified the shared-installer replay's exact runtime
digest `bd2033ef10d2c231234f1e741d2032e3c7057473d0b5af497700d5b874e03d7f`.
All four retained cases contained linked executables and empty stdout and
stderr. Shards 2 and 4 passed in isolation against that runtime with 29,421
and 62,731 checks respectively. This confirms the failures were intermittent
across the recorded runs. The cause of the earlier execution failures remains
unresolved, and the later full native replay remains failed.
[Isolated checker replay](https://github.com/buster14a/buster/actions/runs/47536922661/job/145726319207) · [Raw fixtures and verdicts](pilot-checker-replay.log)

## Refreshed main-based draft

The draft was updated with protected `main` at `e0a6cc17da796078513f68796b082072fe31f279`.
The refreshed draft head `cefc6c40289d4e556086a2da5bb943dbf6bb2789` passed all
four pull request workflows. Its separate full dispatch used that pinned base,
passed all four hosted correctness verdicts, and published its own paired
artifact, ID `15940852655`, with a 558.809-second hosted build barrier.
[Full dispatch](https://github.com/buster14a/buster/actions/runs/47538885750) · [Artifact identity](pilot-refreshed-head-artifact.json)

The Benchpress runner volume had 2,399,735,808 bytes available for staging the
ZIP and its extracted compressed archive. The guard required 2,546,048,574
bytes, rejected the download before requesting any ranges and released the
lock after 7.217 seconds. The transfer now places the ZIP in private `/tmp`
staging when the destination volume can hold the verified compressed archive
alone. Both runtime consumers release the compressed and extracted staging
copies after activation. The follow-up replay uses the same successful
hosted producer and verified ZIP, with the updated transfer and installer.
[Runner job](https://github.com/buster14a/buster/actions/runs/47538885750/job/145746701276) · [Raw hook and phase records](pilot-refreshed-head-hooks.log) · [Follow-up replay](https://github.com/buster14a/buster/actions/runs/47543941850)

## Successful replay with both staging fallbacks

The follow-up selected private `/tmp` staging for both the ZIP transfer and
the expanded bundle. Its installer was `7e3eea641073fa875f790c499336ee3ec3dfd1a3`.
The replay checked the producer ZIP's GitHub digest and carried both inner
digests into native admission. Transfer took 18 seconds by the job timestamps.
Verification and extraction took 17 seconds. Activation took 23 seconds,
including 7 seconds for baking and table checks. The runner hooks recorded
301.710 seconds of exclusive occupation through the seal.

The full native inventory completed 171 commands with zero failures and one
producer-attested ownership skip. Both typed-postorder checker shards passed.
The archived preparation receipt records `native=passed`, the exact source
and base above, and the installed runtime digest
`7790aa94bb104316941d28ea41e220134a3b50367ee19d04fb63461e282f1d62`.
This replay covers full preparation and native correctness for the refreshed
pair. The earlier matched control and replay provide the lock comparison.
[Passing runner job](https://github.com/buster14a/buster/actions/runs/47543941850/job/145748453961) · [Raw hooks and verdicts](pilot-refreshed-replay-hooks.log) · [Job timings](pilot-refreshed-replay-job.json) · [Verified preparation receipt](pilot-refreshed-replay-preparation.json)

---
Agent session: 6b13fa0a-9604-83eb-acd8-d19fb054d049 (OpenAI Codex session ID; no share URL is exposed)
Model: OpenAI / GPT-6 (Codex)
