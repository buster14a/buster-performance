## Nightly main measurements: cycle 2026-12-11

Mode: **run**. Europe/Madrid time 09:31 CET, after the window (02:00 to 08:00).

Snapshot: `0a49a1bff23c249afaa5a34613f79bbb43eb50ab`, pinned earlier this cycle, the newest of 2387 first-parent states in scope, from `a98b996eee47`, the epoch: the main commit that added the nightly worker. The 0 first-parent states of the last fortnight before it are out of scope: their workflow can't run as a nightly worker, and their coverage is what their pushes and the old daily run measured.
This cycle's comprehensive run measures `0a49a1bff23c249afaa5a34613f79bbb43eb50ab`, the snapshot.

**Full snapshot measurement**: **complete**. Target: `0a49a1bff23c249afaa5a34613f79bbb43eb50ab` (pinned snapshot). Latest observed attempt: [run 48686960799, attempt 1](https://github.com/buster14a/buster/actions/runs/48686960799/attempts/1). Recorded coverage: `full`; hardware: `admit`. Paired with `68090622c449f2278c46df402773adb0de1a65ba`.
Snapshot admission records this cycle, including earlier attempts: 0 failed or blocked, 0 interrupted.

| Status | States |
| --- | ---: |
| not-required | 96 |
| complete | 619 |
| covered | 0 |
| moved | 0 |
| in-flight | 0 |
| blocked-native | 0 |
| blocked-hosted | 0 |
| failed | 0 |
| ready | 0 |
| preparing | 0 |
| needs-preparation | 0 |
| awaiting-pair | 0 |
| bisecting | 0 |
| legacy | 1672 |

Covered by a snapshot pair that recorded no moves, or by a moved pair's probes, and counted with the measured states: 0. Complete by a pull request's reused measurement: 0. This cycle: 1 hardware runs selected, 1 completed, 0 failed or blocked, 0 deferred; 0 hosted preparations.
Carried over: nothing retryable.
Legacy: 1672 code states at or before `68090622c449`, the first snapshot pair's base, that no run measured; they are counted here, not retried and not outstanding, since the pairs measure every state after it.
Outstanding code coverage: none.
Capacity: 2.9 enumerated code states a day arrived; 26.3 newly measured or covered states per closed calendar cycle (20 arrivals, 184 first completions, 7 cycles, 2026-12-05 through 2026-12-11 inclusive). Zero-admission dates are included.
Arrival interval: [1796367600, 1796972400) Unix seconds, 08:00 Madrid before the first cycle through 08:00 of the last, from main enumerated through `4c970941e9f1b5f3cac747a23447c0c97673daf0`, including states after the pin. First completions concern the pinned scope and use the request's cycle date; a snapshot pair's run first completes every state it covers; repeated measurements and coverage first gained outside nightly admissions do not add capacity.
The arrivals leave out 363 legacy code states committed in that interval: no cycle measures them.

Merge queue: 1457 states since `a6ba875e9d5a`, the first a candidate's run tested; 0 without a passing candidate's run of their own commit.

### Evidence

- `0a49a1bff23c` complete: https://github.com/buster14a/buster/actions/runs/48686960799
- `ecfef4b6a1a3` complete: https://github.com/buster14a/buster/actions/runs/46550395145
- `f367150212c5` complete: https://github.com/buster14a/buster/actions/runs/48487735752
- `fb8af3f8375b` complete: https://github.com/buster14a/buster/actions/runs/48486878995
- `ef400844751f` complete: https://github.com/buster14a/buster/actions/runs/48485735518
- `37a036553086` complete: https://github.com/buster14a/buster/actions/runs/48484795648
- `a3552aba077b` complete: https://github.com/buster14a/buster/actions/runs/48483653845
- `061effd6c49f` complete: https://github.com/buster14a/buster/actions/runs/48482510772
- `8025efde1aa1` complete: https://github.com/buster14a/buster/actions/runs/48481217161
- `6152e05d3b38` complete: https://github.com/buster14a/buster/actions/runs/48480283759
- `55008c81e101` complete: https://github.com/buster14a/buster/actions/runs/48479068450
- `bd5ec85b41bd` complete: https://github.com/buster14a/buster/actions/runs/48478186661
- `94ec1ca8cd41` complete: https://github.com/buster14a/buster/actions/runs/48477203890
- `f067af768d6e` complete: https://github.com/buster14a/buster/actions/runs/48476325263
- `f30ef36154b3` complete: https://github.com/buster14a/buster/actions/runs/48475340627
- `e5c975f1e72e` complete: https://github.com/buster14a/buster/actions/runs/48474196042
- `6854dc425736` complete: https://github.com/buster14a/buster/actions/runs/48472873943
- `58f9c3273816` complete: https://github.com/buster14a/buster/actions/runs/48471733801
- `b6c9be1f276d` complete: https://github.com/buster14a/buster/actions/runs/48470943167
- `f758fca1e702` complete: https://github.com/buster14a/buster/actions/runs/48469995491
- `ff9bad73bc76` complete: https://github.com/buster14a/buster/actions/runs/48469033172
- `35fa77d2f59c` complete: https://github.com/buster14a/buster/actions/runs/48468096220
- `98e63e812f68` complete: https://github.com/buster14a/buster/actions/runs/48467164490
- `4befd6d8b5af` complete: https://github.com/buster14a/buster/actions/runs/48466085577
- `c780911220e3` complete: https://github.com/buster14a/buster/actions/runs/48464958228
- `3ef8c995f6ab` complete: https://github.com/buster14a/buster/actions/runs/48464141162
- `33a2f6a65166` complete: https://github.com/buster14a/buster/actions/runs/48462826745
- `1452a6b55ade` complete: https://github.com/buster14a/buster/actions/runs/48456791480
- `9d9279434b11` complete: https://github.com/buster14a/buster/actions/runs/48455855363
- `1c9b1fbdc5af` complete: https://github.com/buster14a/buster/actions/runs/48454927525
- `eb4112e6bc48` complete: https://github.com/buster14a/buster/actions/runs/48453738845
- `6d6dd51e725a` complete: https://github.com/buster14a/buster/actions/runs/48452859266
- `002bd4b792d4` complete: https://github.com/buster14a/buster/actions/runs/48451672690
- `c5a13f2f731e` complete: https://github.com/buster14a/buster/actions/runs/48450462215
- `b9011df8a448` complete: https://github.com/buster14a/buster/actions/runs/48449611641
- `4626ab0fd860` complete: https://github.com/buster14a/buster/actions/runs/48448498787
- `9bf88ac660c8` complete: https://github.com/buster14a/buster/actions/runs/48447386739
- `96fac43e0eb3` complete: https://github.com/buster14a/buster/actions/runs/48244657320
- `1b9821afe448` complete: https://github.com/buster14a/buster/actions/runs/48243718479
- `e99d3f9d1143` complete: https://github.com/buster14a/buster/actions/runs/48242367877

### Remaining, oldest first

- none
