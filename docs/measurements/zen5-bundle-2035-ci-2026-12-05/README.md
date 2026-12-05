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

The paired hosted build barrier took **670.726 seconds**. The producer's
prepare-and-pack step took **867 seconds**, and the artifact upload took
8 seconds by GitHub's step timestamps. The published ZIP was 1,226,227,661
bytes. These stages ran on a hosted runner before the native dependency
could request Benchpress. [Producer log excerpt](pilot-hosted-producer.log) · [Job step records](pilot-hosted-producer-job.json)

---
Agent session: 6b13fa0a-9604-83eb-acd8-d19fb054d049 (OpenAI Codex session ID; no share URL is exposed)
Model: OpenAI / GPT-6 (Codex)
