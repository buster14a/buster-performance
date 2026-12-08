## Nightly main measurements: cycle 2026-12-09

Mode: **dry run (nothing dispatched)**. Europe/Madrid time 02:05 CET, inside the window (02:00 to 08:00).

Snapshot: `4c15876a24b51b72ce8ba8fca7db4d49cc03a0f9`, pinned earlier this cycle, the newest of 2198 first-parent states in scope, from `a98b996eee47`, the epoch: the main commit that added the nightly worker. The 0 first-parent states of the last fortnight before it are out of scope: their workflow can't run as a nightly worker, and their coverage is what their pushes and the old daily run measured.
This cycle's comprehensive run measures `4c15876a24b51b72ce8ba8fca7db4d49cc03a0f9`, the snapshot.

**Full snapshot measurement**: **not observed**. No completed full coverage record is confirmed for this admission.
Snapshot admission records this cycle, including earlier attempts: 0 failed or blocked, 0 interrupted.

| Status | States |
| --- | ---: |
| not-required | 94 |
| complete | 536 |
| covered | 0 |
| moved | 0 |
| in-flight | 0 |
| blocked-native | 638 |
| blocked-hosted | 80 |
| failed | 50 |
| ready | 402 |
| preparing | 0 |
| needs-preparation | 0 |
| awaiting-pair | 398 |
| bisecting | 0 |
| legacy | 0 |

Covered by a snapshot pair that recorded no moves, or by a moved pair's probes, and counted with the measured states: 0. Complete by a pull request's reused measurement: 0. This cycle: 1 hardware runs selected, 0 completed, 0 failed or blocked, 0 deferred; 0 hosted preparations.
Carried over: 402 states; the oldest is `c0903d591298af96e2b234a2f58c9e9ae1abe6d0`, committed 391.6 hours ago. These are retryable states only.
Awaiting the next snapshot's pair: 398 states after `ecfef4b6a1a3`, the latest comprehensively measured state; a pair that records no moves covers them, and none is measured alone.
Outstanding code coverage: 1568 unmeasured states (402 retryable, 398 awaiting the next pair, 768 blocked or failed); the oldest is `81d5c137bfa94b8b689bf6d65f91b461de9ae8ad`, committed 841.0 hours ago.
Capacity: 54.0 enumerated code states a day arrived; 28.7 newly measured or covered states per closed calendar cycle (378 arrivals, 201 first completions, 7 cycles, 2026-12-02 through 2026-12-08 inclusive). Zero-admission dates are included.
Arrival interval: [1796108400, 1796713200) Unix seconds, 08:00 Madrid before the first cycle through 08:00 of the last, from main enumerated through `4c15876a24b51b72ce8ba8fca7db4d49cc03a0f9`, including states after the pin. First completions concern the pinned scope and use the request's cycle date; a snapshot pair's run first completes every state it covers; repeated measurements and coverage first gained outside nightly admissions do not add capacity.

Merge queue: 1268 states since `a6ba875e9d5a`, the first a candidate's run tested; 0 without a passing candidate's run of their own commit.

**The backlog cannot drain at this rate**: arrivals exceed the observed nightly capacity, or the oldest unmeasured code state is over three days old. Blocked and failed states still lack coverage.

### Evidence

- `18f6be70c481` blocked-native: https://github.com/buster14a/buster/actions/runs/46784508430
- `ecfef4b6a1a3` complete: https://github.com/buster14a/buster/actions/runs/46550395145
- `3c81242b768e` blocked-native: https://github.com/buster14a/buster/actions/runs/46332536218
- `7629bd5331e1` blocked-native: https://github.com/buster14a/buster/actions/runs/46209245303
- `a62529650c38` blocked-native: https://github.com/buster14a/buster/actions/runs/45920191862
- `86427a9f58dd` blocked-native: https://github.com/buster14a/buster/actions/runs/45732894905
- `1c5287c369e4` blocked-native: https://github.com/buster14a/buster/actions/runs/45522673652
- `16ed0534fa45` complete: https://github.com/buster14a/buster/actions/runs/45092455320
- `937017acab18` complete: https://github.com/buster14a/buster/actions/runs/47979315542
- `f7102034b5b6` complete: https://github.com/buster14a/buster/actions/runs/47978337012
- `13519896d0af` complete: https://github.com/buster14a/buster/actions/runs/47976716183
- `894da5c50d7f` complete: https://github.com/buster14a/buster/actions/runs/47975634789
- `f86aaebe0ff6` complete: https://github.com/buster14a/buster/actions/runs/47974651918
- `0dfffd374685` complete: https://github.com/buster14a/buster/actions/runs/47973811555
- `151908e06777` complete: https://github.com/buster14a/buster/actions/runs/47972755152
- `c3cf49ce2e51` complete: https://github.com/buster14a/buster/actions/runs/47971739919
- `b20ba323ac0f` complete: https://github.com/buster14a/buster/actions/runs/47970928301
- `caded1ff5eb2` complete: https://github.com/buster14a/buster/actions/runs/47969753791
- `3c0ec6e2ee97` complete: https://github.com/buster14a/buster/actions/runs/47968945317
- `88c16ce542a7` complete: https://github.com/buster14a/buster/actions/runs/47968138912
- `f377e4e46c78` complete: https://github.com/buster14a/buster/actions/runs/47966950843
- `ca23e285660c` complete: https://github.com/buster14a/buster/actions/runs/47764455261
- `9cfb47c600c7` complete: https://github.com/buster14a/buster/actions/runs/47763600965
- `6595c52a9f24` complete: https://github.com/buster14a/buster/actions/runs/47762829702
- `363f3dd89108` complete: https://github.com/buster14a/buster/actions/runs/47761686868
- `bc79aa2453ba` complete: https://github.com/buster14a/buster/actions/runs/47760802245
- `d7e2db2a86bd` complete: https://github.com/buster14a/buster/actions/runs/47759564826
- `14732b1ddf44` complete: https://github.com/buster14a/buster/actions/runs/47758532396
- `4874b2a90aeb` complete: https://github.com/buster14a/buster/actions/runs/47752908389
- `2b52066a7517` complete: https://github.com/buster14a/buster/actions/runs/47751969718
- `aa2a6f5ed5a2` complete: https://github.com/buster14a/buster/actions/runs/47750890273
- `ef3d3769aa40` complete: https://github.com/buster14a/buster/actions/runs/47749851518
- `81ea02d775f0` complete: https://github.com/buster14a/buster/actions/runs/47748783288
- `9a2cd4b80023` complete: https://github.com/buster14a/buster/actions/runs/47748076459
- `2e4eb0036803` complete: https://github.com/buster14a/buster/actions/runs/47747106476
- `44a308708c08` complete: https://github.com/buster14a/buster/actions/runs/47746298628
- `8cd0dd30709a` complete: https://github.com/buster14a/buster/actions/runs/47745266257
- `0a408b6a394b` complete: https://github.com/buster14a/buster/actions/runs/47744325628
- `e20c6ff98e3a` complete: https://github.com/buster14a/buster/actions/runs/47743297727
- `f1fcdf2a014d` complete: https://github.com/buster14a/buster/actions/runs/47742393994

### Remaining, oldest first

- `c0903d591298` ready
- `547c3d049850` ready
- `59134083a291` ready
- `4c28fed8915c` ready
- `95a789ad81b3` ready
- `c453a56db4d2` ready
- `3a4552e5c7ba` ready
- `1f7ce98f1723` ready
- `a891cc0588d7` ready
- `e9cbc3d72e83` ready
- `9ba3d792b539` ready
- `b50d3125c9c4` ready
- `c90bf844e9f3` ready
- `4704727a179e` ready
- `0367a836e939` ready
- `c8234d2e882c` ready
- `9eb90f61d508` ready
- `4d3ab247d368` ready
- `d43345393fe7` ready
- `1245f24d470c` ready
- `00f3859d810b` ready
- `3e288832a34d` ready
- `0a08c8dd5407` ready
- `8e25d3b8d6bb` ready
- `7570f86dfdd7` ready
- `497deeffd8dc` ready
- `2a613c7b6954` ready
- `90c394e60ecd` ready
- `6198ff0003ea` ready
- `5984934d532e` ready
- ...
