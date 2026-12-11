# Independent nightly calendar observation

Expected first cycle: `2026-11-07`. Observed at 2026-12-11T09:51:57Z.

Hardware must finish by **08:00 Europe/Madrid** (or the immutable worker's earlier deadline). Coverage publication has a separate **two-hour grace, until 10:00 Madrid**. A late publication may prove on-time hardware; later hardware cannot repair a closed cycle. The latest admitted snapshot attempt determines its status; targeted work and hosted preparation never complete a full measurement.

Collection: 2026-12-11T09:41:25Z to 2026-12-11T09:51:57Z; ledger published 2026-12-11T08:31:41Z. Evidence receipt: **available**.

This is a bounded observation, not an atomic API snapshot. Receipt freshness ends at 2026-12-11T09:56:25Z; an older saved green report is historical evidence, not a current pass.

## 2026-11-07 — complete-at-pin

on-time full native measurement. Reporting grace: elapsed. Hardware deadline: 2026-11-07T07:00:00Z; reporting deadline: 2026-11-07T09:00:00Z.

Original pin: `f4272a467c00a3ed01571fa814366f7e30653625`; [coordinator 42291560228](https://github.com/buster14a/buster/actions/runs/42291560228).

Retained admission history: 0 failed/blocked, 0 interrupted.

- Hosted preparation [run 42293408023, attempt 1](https://github.com/buster14a/buster/actions/runs/42293408023/attempts/1): SHA `f4272a467c00a3ed01571fa814366f7e30653625`, request `20261107.42291560228.1.defer`; API `success`. Declared coverage `full`, native `-` (`run`), hardware `skip`, record outcome `deferred`; inventory `1d2f09a0a7d9315b2a42231f45e2e30a515179ec`, worker `b3d6f5383f5ed0080b32fa0cfc7467125672925e`. Declared measure `-`, selector `skipped`, host `-`. Hosted diagnostics: scope `full`, tests `success`, fuzz `success`. Operator override: -.

- Snapshot admission [run 42321791875, attempt 1](https://github.com/buster14a/buster/actions/runs/42321791875/attempts/1): SHA `f4272a467c00a3ed01571fa814366f7e30653625`, request `20261107.42291560228.10001.admit`; API `success`. Declared coverage `full`, native `passed` (`run`), hardware `admit`, record outcome `complete`; inventory `1d2f09a0a7d9315b2a42231f45e2e30a515179ec`, worker `b3d6f5383f5ed0080b32fa0cfc7467125672925e`. Declared measure `-`, selector `skipped`, host `9700X/6.18.50-2-lts/0xb404038/gcc-16.2.1/glibc_2.44/sw-bdb9cac7a839f792`. Hosted diagnostics: scope `plain`, tests `skipped`, fuzz `skipped`. Operator override: -. Native [job 128247939568](https://github.com/buster14a/buster/actions/runs/42321791875/job/128247939568): `success`; started 2026-11-07T01:54:04Z; finished 2026-11-07T02:14:23Z; coverage published 2026-11-07T02:14:31Z.

- Immutable ledger: [run 42293408023, attempt 1](https://github.com/buster14a/buster/actions/runs/42293408023/attempts/1), SHA `f4272a467c00a3ed01571fa814366f7e30653625`, `deferred`, coverage `full`, hosted preparation.

- Immutable ledger: [run 42321791875, attempt 1](https://github.com/buster14a/buster/actions/runs/42321791875/attempts/1), SHA `f4272a467c00a3ed01571fa814366f7e30653625`, `complete`, coverage `full`, admitted snapshot.

## 2026-11-08 — failed

blocked-native. Reporting grace: elapsed. Hardware deadline: 2026-11-08T07:00:00Z; reporting deadline: 2026-11-08T09:00:00Z.

Original pin: `94e166ec6cc8a57579d5f21cd1423124a9194371`; [coordinator 42405796926](https://github.com/buster14a/buster/actions/runs/42405796926).

Retained admission history: 1 failed/blocked, 0 interrupted.

- Hosted preparation [run 42414073687, attempt 1](https://github.com/buster14a/buster/actions/runs/42414073687/attempts/1): SHA `94e166ec6cc8a57579d5f21cd1423124a9194371`, request `20261108.42405796926.1.defer`; API `failure`. Declared coverage `full`, native `-` (`run`), hardware `skip`, record outcome `blocked-hosted`; inventory `1edee5a5059c1949db9241e95a6bf32014b5eccb`, worker `0e3275872c62076ba76833f22276896c11fc77a7`. Declared measure `-`, selector `skipped`, host `-`. Hosted diagnostics: scope `full`, tests `failure`, fuzz `success`. Operator override: -.

- Snapshot admission [run 42432525416, attempt 1](https://github.com/buster14a/buster/actions/runs/42432525416/attempts/1): SHA `94e166ec6cc8a57579d5f21cd1423124a9194371`, request `20261108.42405796926.10001.admit`; API `failure`. Declared coverage `full`, native `started` (`run`), hardware `admit`, record outcome `blocked-native`; inventory `1edee5a5059c1949db9241e95a6bf32014b5eccb`, worker `0e3275872c62076ba76833f22276896c11fc77a7`. Declared measure `-`, selector `skipped`, host `9700X/6.18.50-2-lts/0xb404038/gcc-16.2.1/glibc_2.44/sw-bdb9cac7a839f792`. Hosted diagnostics: scope `plain`, tests `skipped`, fuzz `skipped`. Operator override: -. Native [job 128584415212](https://github.com/buster14a/buster/actions/runs/42432525416/job/128584415212): `failure`; started 2026-11-08T01:10:58Z; finished 2026-11-08T01:16:12Z; coverage published 2026-11-08T01:16:23Z.

- Immutable ledger: [run 42414073687, attempt 1](https://github.com/buster14a/buster/actions/runs/42414073687/attempts/1), SHA `94e166ec6cc8a57579d5f21cd1423124a9194371`, `blocked-hosted`, coverage `full`, hosted preparation.

- Immutable ledger: [run 42432525416, attempt 1](https://github.com/buster14a/buster/actions/runs/42432525416/attempts/1), SHA `94e166ec6cc8a57579d5f21cd1423124a9194371`, `blocked-native`, coverage `full`, admitted snapshot.

## 2026-11-09 — failed

blocked-native. Reporting grace: elapsed. Hardware deadline: 2026-11-09T07:00:00Z; reporting deadline: 2026-11-09T09:00:00Z.

Original pin: `595f06cde6f09b81900a5742939d7a0466191199`; [coordinator 42515476975](https://github.com/buster14a/buster/actions/runs/42515476975).

Retained admission history: 1 failed/blocked, 0 interrupted.

- Hosted preparation [run 42523364069, attempt 1](https://github.com/buster14a/buster/actions/runs/42523364069/attempts/1): SHA `595f06cde6f09b81900a5742939d7a0466191199`, request `20261109.42515476975.1.defer`; API `failure`. Declared coverage `full`, native `-` (`run`), hardware `skip`, record outcome `blocked-hosted`; inventory `c388aed769e8a809bc0750eeba027c6cafb290dd`, worker `9ca0f719a1b90f97a94cb8d395a0619f8567d3f1`. Declared measure `-`, selector `skipped`, host `-`. Hosted diagnostics: scope `full`, tests `failure`, fuzz `success`. Operator override: -.

- Snapshot admission [run 42543322471, attempt 1](https://github.com/buster14a/buster/actions/runs/42543322471/attempts/1): SHA `595f06cde6f09b81900a5742939d7a0466191199`, request `20261109.42515476975.10001.admit`; API `failure`. Declared coverage `full`, native `started` (`run`), hardware `admit`, record outcome `blocked-native`; inventory `c388aed769e8a809bc0750eeba027c6cafb290dd`, worker `9ca0f719a1b90f97a94cb8d395a0619f8567d3f1`. Declared measure `-`, selector `skipped`, host `9700X/6.18.50-2-lts/0xb404038/gcc-16.2.1/glibc_2.44/sw-bdb9cac7a839f792`. Hosted diagnostics: scope `plain`, tests `skipped`, fuzz `skipped`. Operator override: -. Native [job 128922987469](https://github.com/buster14a/buster/actions/runs/42543322471/job/128922987469): `failure`; started 2026-11-09T01:02:08Z; finished 2026-11-09T01:06:00Z; coverage published 2026-11-09T01:06:08Z.

- Immutable ledger: [run 42523364069, attempt 1](https://github.com/buster14a/buster/actions/runs/42523364069/attempts/1), SHA `595f06cde6f09b81900a5742939d7a0466191199`, `blocked-hosted`, coverage `full`, hosted preparation.

- Immutable ledger: [run 42543322471, attempt 1](https://github.com/buster14a/buster/actions/runs/42543322471/attempts/1), SHA `595f06cde6f09b81900a5742939d7a0466191199`, `blocked-native`, coverage `full`, admitted snapshot.

## 2026-11-10 — failed

blocked-native. Reporting grace: elapsed. Hardware deadline: 2026-11-10T07:00:00Z; reporting deadline: 2026-11-10T09:00:00Z.

Original pin: `647340a44ae189d2c0f3ec903c71597609e59640`; [coordinator 42722948570](https://github.com/buster14a/buster/actions/runs/42722948570).

Retained admission history: 1 failed/blocked, 0 interrupted.

- Hosted preparation [run 42723436389, attempt 1](https://github.com/buster14a/buster/actions/runs/42723436389/attempts/1): SHA `647340a44ae189d2c0f3ec903c71597609e59640`, request `20261110.42722948570.1.defer`; API `failure`. Declared coverage `full`, native `-` (`run`), hardware `skip`, record outcome `blocked-hosted`; inventory `858140b6efed2f504d202af2aa414987026bdf33`, worker `e8909d84bdd54e3852a53886a198ce866489be74`. Declared measure `-`, selector `skipped`, host `-`. Hosted diagnostics: scope `full`, tests `success`, fuzz `failure`. Operator override: -.

- Snapshot admission [run 42732660559, attempt 1](https://github.com/buster14a/buster/actions/runs/42732660559/attempts/1): SHA `647340a44ae189d2c0f3ec903c71597609e59640`, request `20261110.42722948570.10001.admit`; API `failure`. Declared coverage `full`, native `started` (`run`), hardware `admit`, record outcome `blocked-native`; inventory `858140b6efed2f504d202af2aa414987026bdf33`, worker `e8909d84bdd54e3852a53886a198ce866489be74`. Declared measure `-`, selector `skipped`, host `9700X/6.18.50-2-lts/0xb404038/gcc-16.2.1/glibc_2.44/sw-bdb9cac7a839f792`. Hosted diagnostics: scope `plain`, tests `skipped`, fuzz `skipped`. Operator override: -. Native [job 129554428362](https://github.com/buster14a/buster/actions/runs/42732660559/job/129554428362): `failure`; started 2026-11-10T01:01:33Z; finished 2026-11-10T01:05:33Z; coverage published 2026-11-10T01:05:44Z.

- Immutable ledger: [run 42723436389, attempt 1](https://github.com/buster14a/buster/actions/runs/42723436389/attempts/1), SHA `647340a44ae189d2c0f3ec903c71597609e59640`, `blocked-hosted`, coverage `full`, hosted preparation.

- Immutable ledger: [run 42732660559, attempt 1](https://github.com/buster14a/buster/actions/runs/42732660559/attempts/1), SHA `647340a44ae189d2c0f3ec903c71597609e59640`, `blocked-native`, coverage `full`, admitted snapshot.

## 2026-11-11 — failed

blocked-native. Reporting grace: elapsed. Hardware deadline: 2026-11-11T07:00:00Z; reporting deadline: 2026-11-11T09:00:00Z.

Original pin: `49597116123352fd6a32330989ef023af76e7963`; [coordinator 42903248110](https://github.com/buster14a/buster/actions/runs/42903248110).

Retained admission history: 1 failed/blocked, 0 interrupted.

- Hosted preparation [run 42904143322, attempt 1](https://github.com/buster14a/buster/actions/runs/42904143322/attempts/1): SHA `49597116123352fd6a32330989ef023af76e7963`, request `20261111.42903248110.1.defer`; API `failure`. Declared coverage `full`, native `-` (`run`), hardware `skip`, record outcome `blocked-hosted`; inventory `ade2cc9deaf381cde6f6e27624aa13a7c69c7d0c`, worker `1dc02ea4e6d40775a519369d99ae09425188340a`. Declared measure `-`, selector `skipped`, host `-`. Hosted diagnostics: scope `full`, tests `failure`, fuzz `success`. Operator override: -.

- Snapshot admission [run 42935846494, attempt 1](https://github.com/buster14a/buster/actions/runs/42935846494/attempts/1): SHA `49597116123352fd6a32330989ef023af76e7963`, request `20261111.42903248110.10001.admit`; API `failure`. Declared coverage `full`, native `started` (`run`), hardware `admit`, record outcome `blocked-native`; inventory `ade2cc9deaf381cde6f6e27624aa13a7c69c7d0c`, worker `1dc02ea4e6d40775a519369d99ae09425188340a`. Declared measure `-`, selector `skipped`, host `9700X/6.18.50-2-lts/0xb404038/gcc-16.2.1/glibc_2.44/sw-bdb9cac7a839f792`. Hosted diagnostics: scope `plain`, tests `skipped`, fuzz `skipped`. Operator override: -. Native [job 130245786754](https://github.com/buster14a/buster/actions/runs/42935846494/job/130245786754): `failure`; started 2026-11-11T01:01:56Z; finished 2026-11-11T01:05:59Z; coverage published 2026-11-11T01:06:10Z.

- Immutable ledger: [run 42904143322, attempt 1](https://github.com/buster14a/buster/actions/runs/42904143322/attempts/1), SHA `49597116123352fd6a32330989ef023af76e7963`, `blocked-hosted`, coverage `full`, hosted preparation.

- Immutable ledger: [run 42935846494, attempt 1](https://github.com/buster14a/buster/actions/runs/42935846494/attempts/1), SHA `49597116123352fd6a32330989ef023af76e7963`, `blocked-native`, coverage `full`, admitted snapshot.

## 2026-11-12 — interrupted

snapshot attempt cancelled or timed out. Reporting grace: elapsed. Hardware deadline: 2026-11-12T07:00:00Z; reporting deadline: 2026-11-12T09:00:00Z.

Original pin: `0bad019488725b34a596204ad3bc8065848698c0`; [coordinator 43106647350](https://github.com/buster14a/buster/actions/runs/43106647350).

Retained admission history: 0 failed/blocked, 1 interrupted.

- Hosted preparation [run 43108435365, attempt 1](https://github.com/buster14a/buster/actions/runs/43108435365/attempts/1): SHA `0bad019488725b34a596204ad3bc8065848698c0`, request `20261112.43106647350.1.defer`; API `success`. Declared coverage `full`, native `-` (`run`), hardware `skip`, record outcome `deferred`; inventory `8db588781b8899db4fbd4e37174cbd13ee523ac2`, worker `ff2bf58e418b6d4a33930e8b0c24aa124c81fe3d`. Declared measure `-`, selector `skipped`, host `-`. Hosted diagnostics: scope `full`, tests `success`, fuzz `success`. Operator override: -.

- Snapshot admission [run 43131788329, attempt 1](https://github.com/buster14a/buster/actions/runs/43131788329/attempts/1): SHA `0bad019488725b34a596204ad3bc8065848698c0`, request `20261112.43106647350.10002.admit`; API `cancelled`. Declared coverage `full`, native `-` (`run`), hardware `admit`, record outcome `interrupted`; inventory `8db588781b8899db4fbd4e37174cbd13ee523ac2`, worker `ff2bf58e418b6d4a33930e8b0c24aa124c81fe3d`. Declared measure `-`, selector `skipped`, host `-`. Hosted diagnostics: scope `plain`, tests `skipped`, fuzz `skipped`. Operator override: -. Native [job 130897617628](https://github.com/buster14a/buster/actions/runs/43131788329/job/130897617628): `cancelled`; started 2026-11-12T01:03:58Z; finished 2026-11-12T01:33:58Z; coverage published 2026-11-12T01:34:09Z.

- Immutable ledger: [run 43108435365, attempt 1](https://github.com/buster14a/buster/actions/runs/43108435365/attempts/1), SHA `0bad019488725b34a596204ad3bc8065848698c0`, `deferred`, coverage `full`, hosted preparation.

- Immutable ledger: [run 43131788329, attempt 1](https://github.com/buster14a/buster/actions/runs/43131788329/attempts/1), SHA `0bad019488725b34a596204ad3bc8065848698c0`, `interrupted`, coverage `full`, admitted snapshot.

## 2026-11-13 — complete-at-pin

on-time full native measurement. Reporting grace: elapsed. Hardware deadline: 2026-11-13T07:00:00Z; reporting deadline: 2026-11-13T09:00:00Z.

Original pin: `090b0faa8c591869b45903111e1cf845c32d7e97`; [coordinator 43313968590](https://github.com/buster14a/buster/actions/runs/43313968590).

Retained admission history: 0 failed/blocked, 0 interrupted.

- Hosted preparation [run 43314889186, attempt 1](https://github.com/buster14a/buster/actions/runs/43314889186/attempts/1): SHA `090b0faa8c591869b45903111e1cf845c32d7e97`, request `20261113.43313968590.1.defer`; API `failure`. Declared coverage `full`, native `-` (`run`), hardware `skip`, record outcome `blocked-hosted`; inventory `bcd04645e45938787c70e4b3dc0a20a6cd2a9eb2`, worker `3b5b1a30bdde67e8eebb2b191e4285839475ae12`. Declared measure `-`, selector `skipped`, host `-`. Hosted diagnostics: scope `full`, tests `failure`, fuzz `success`. Operator override: -.

- Snapshot admission [run 43341714661, attempt 1](https://github.com/buster14a/buster/actions/runs/43341714661/attempts/1): SHA `090b0faa8c591869b45903111e1cf845c32d7e97`, request `20261113.43313968590.10002.admit`; API `success`. Declared coverage `full`, native `passed` (`run`), hardware `admit`, record outcome `complete`; inventory `bcd04645e45938787c70e4b3dc0a20a6cd2a9eb2`, worker `3b5b1a30bdde67e8eebb2b191e4285839475ae12`. Declared measure `-`, selector `skipped`, host `9700X/6.18.50-2-lts/0xb404038/gcc-16.2.1/glibc_2.44/sw-b5a1fef553d0fd0e`. Hosted diagnostics: scope `plain`, tests `skipped`, fuzz `skipped`. Operator override: -. Native [job 131611530648](https://github.com/buster14a/buster/actions/runs/43341714661/job/131611530648): `success`; started 2026-11-13T01:02:10Z; finished 2026-11-13T01:24:11Z; coverage published 2026-11-13T01:24:24Z.

- Immutable ledger: [run 43314889186, attempt 1](https://github.com/buster14a/buster/actions/runs/43314889186/attempts/1), SHA `090b0faa8c591869b45903111e1cf845c32d7e97`, `blocked-hosted`, coverage `full`, hosted preparation.

- Immutable ledger: [run 43341714661, attempt 1](https://github.com/buster14a/buster/actions/runs/43341714661/attempts/1), SHA `090b0faa8c591869b45903111e1cf845c32d7e97`, `complete`, coverage `full`, admitted snapshot.

## 2026-11-14 — complete-at-pin

on-time full native measurement. Reporting grace: elapsed. Hardware deadline: 2026-11-14T07:00:00Z; reporting deadline: 2026-11-14T09:00:00Z.

Original pin: `013ceb61349312a1814529b35812bf7cc84fdb5c`; [coordinator 43510227217](https://github.com/buster14a/buster/actions/runs/43510227217).

Retained admission history: 0 failed/blocked, 0 interrupted.

- Hosted preparation [run 43511039105, attempt 1](https://github.com/buster14a/buster/actions/runs/43511039105/attempts/1): SHA `013ceb61349312a1814529b35812bf7cc84fdb5c`, request `20261114.43510227217.1.defer`; API `success`. Declared coverage `full`, native `-` (`run`), hardware `skip`, record outcome `deferred`; inventory `8f3b73ca49e55419cb5585e2c7245e18497ec686`, worker `51d7d4eeef10d32a8ada028de774cf2ea713b28e`. Declared measure `-`, selector `skipped`, host `-`. Hosted diagnostics: scope `full`, tests `success`, fuzz `success`. Operator override: -.

- Snapshot admission [run 43538151259, attempt 1](https://github.com/buster14a/buster/actions/runs/43538151259/attempts/1): SHA `013ceb61349312a1814529b35812bf7cc84fdb5c`, request `20261114.43510227217.10001.admit`; API `success`. Declared coverage `full`, native `passed` (`run`), hardware `admit`, record outcome `complete`; inventory `8f3b73ca49e55419cb5585e2c7245e18497ec686`, worker `51d7d4eeef10d32a8ada028de774cf2ea713b28e`. Declared measure `-`, selector `skipped`, host `9700X/6.18.50-2-lts/0xb404038/gcc-16.2.1/glibc_2.44/sw-b5a1fef553d0fd0e`. Hosted diagnostics: scope `plain`, tests `skipped`, fuzz `skipped`. Operator override: -. Native [job 132272343159](https://github.com/buster14a/buster/actions/runs/43538151259/job/132272343159): `success`; started 2026-11-14T01:03:40Z; finished 2026-11-14T01:25:47Z; coverage published 2026-11-14T01:25:59Z.

- Immutable ledger: [run 43511039105, attempt 1](https://github.com/buster14a/buster/actions/runs/43511039105/attempts/1), SHA `013ceb61349312a1814529b35812bf7cc84fdb5c`, `deferred`, coverage `full`, hosted preparation.

- Immutable ledger: [run 43538151259, attempt 1](https://github.com/buster14a/buster/actions/runs/43538151259/attempts/1), SHA `013ceb61349312a1814529b35812bf7cc84fdb5c`, `complete`, coverage `full`, admitted snapshot.

## 2026-11-15 — interrupted

snapshot attempt cancelled or timed out. Reporting grace: elapsed. Hardware deadline: 2026-11-15T07:00:00Z; reporting deadline: 2026-11-15T09:00:00Z.

Original pin: `45cd9aec77c4885f55da8f2ee9cace69fa394a85`; [coordinator 43634412925](https://github.com/buster14a/buster/actions/runs/43634412925).

Retained admission history: 0 failed/blocked, 1 interrupted.

- Hosted preparation [run 43640611681, attempt 1](https://github.com/buster14a/buster/actions/runs/43640611681/attempts/1): SHA `45cd9aec77c4885f55da8f2ee9cace69fa394a85`, request `20261115.43634412925.1.defer`; API `success`. Declared coverage `full`, native `-` (`run`), hardware `skip`, record outcome `deferred`; inventory `3cfa6a64563d9934e69d3329b55e26379e4f10a1`, worker `867a26e88753597e13cbd8156119fa461a24f80d`. Declared measure `-`, selector `skipped`, host `-`. Hosted diagnostics: scope `full`, tests `success`, fuzz `success`. Operator override: -.

- Snapshot admission [run 43661227560, attempt 1](https://github.com/buster14a/buster/actions/runs/43661227560/attempts/1): SHA `45cd9aec77c4885f55da8f2ee9cace69fa394a85`, request `20261115.43634412925.10001.admit`; API `cancelled`. Declared coverage `full`, native `passed` (`run`), hardware `admit`, record outcome `interrupted`; inventory `3cfa6a64563d9934e69d3329b55e26379e4f10a1`, worker `867a26e88753597e13cbd8156119fa461a24f80d`. Declared measure `-`, selector `skipped`, host `9700X/6.18.50-2-lts/0xb404038/gcc-16.2.1/glibc_2.44/sw-b5a1fef553d0fd0e`. Hosted diagnostics: scope `plain`, tests `skipped`, fuzz `skipped`. Operator override: -. Native [job 132650899417](https://github.com/buster14a/buster/actions/runs/43661227560/job/132650899417): `cancelled`; started 2026-11-15T01:03:58Z; finished 2026-11-15T01:29:16Z; coverage published 2026-11-15T01:29:26Z.

- Immutable ledger: [run 43640611681, attempt 1](https://github.com/buster14a/buster/actions/runs/43640611681/attempts/1), SHA `45cd9aec77c4885f55da8f2ee9cace69fa394a85`, `deferred`, coverage `full`, hosted preparation.

- Immutable ledger: [run 43661227560, attempt 1](https://github.com/buster14a/buster/actions/runs/43661227560/attempts/1), SHA `45cd9aec77c4885f55da8f2ee9cace69fa394a85`, `interrupted`, coverage `full`, admitted snapshot.

## 2026-11-16 — failed

failed. Reporting grace: elapsed. Hardware deadline: 2026-11-16T07:00:00Z; reporting deadline: 2026-11-16T09:00:00Z.

Original pin: `639e730ed3db10d9d1a2b242bff04b5fb976d206`; [coordinator 43757413939](https://github.com/buster14a/buster/actions/runs/43757413939).

Retained admission history: 1 failed/blocked, 0 interrupted.

- Hosted preparation [run 43761423762, attempt 1](https://github.com/buster14a/buster/actions/runs/43761423762/attempts/1): SHA `639e730ed3db10d9d1a2b242bff04b5fb976d206`, request `20261116.43757413939.1.defer`; API `success`. Declared coverage `full`, native `-` (`run`), hardware `skip`, record outcome `deferred`; inventory `d6ddfcee295cb66cd6b3d93a9fa32ac85423cfce`, worker `867a26e88753597e13cbd8156119fa461a24f80d`. Declared measure `-`, selector `skipped`, host `-`. Hosted diagnostics: scope `full`, tests `success`, fuzz `success`. Operator override: -.

- Snapshot admission [run 43783883267, attempt 1](https://github.com/buster14a/buster/actions/runs/43783883267/attempts/1): SHA `639e730ed3db10d9d1a2b242bff04b5fb976d206`, request `20261116.43757413939.10001.admit`; API `failure`. Declared coverage `full`, native `passed` (`run`), hardware `admit`, record outcome `failed`; inventory `d6ddfcee295cb66cd6b3d93a9fa32ac85423cfce`, worker `867a26e88753597e13cbd8156119fa461a24f80d`. Declared measure `-`, selector `skipped`, host `9700X/6.18.50-2-lts/0xb404038/gcc-16.2.1/glibc_2.44/sw-b5a1fef553d0fd0e`. Hosted diagnostics: scope `plain`, tests `skipped`, fuzz `skipped`. Operator override: -. Native [job 133027261343](https://github.com/buster14a/buster/actions/runs/43783883267/job/133027261343): `failure`; started 2026-11-16T01:03:13Z; finished 2026-11-16T01:23:12Z; coverage published 2026-11-16T01:23:24Z.

- Immutable ledger: [run 43761423762, attempt 1](https://github.com/buster14a/buster/actions/runs/43761423762/attempts/1), SHA `639e730ed3db10d9d1a2b242bff04b5fb976d206`, `deferred`, coverage `full`, hosted preparation.

- Immutable ledger: [run 43783883267, attempt 1](https://github.com/buster14a/buster/actions/runs/43783883267/attempts/1), SHA `639e730ed3db10d9d1a2b242bff04b5fb976d206`, `failed`, coverage `full`, admitted snapshot.

## 2026-11-17 — failed

failed. Reporting grace: elapsed. Hardware deadline: 2026-11-17T07:00:00Z; reporting deadline: 2026-11-17T09:00:00Z.

Original pin: `178c9e2606fb086025126d6f2521098342c75773`; [coordinator 43981619657](https://github.com/buster14a/buster/actions/runs/43981619657).

Retained admission history: 1 failed/blocked, 0 interrupted.

- Hosted preparation [run 43982345178, attempt 1](https://github.com/buster14a/buster/actions/runs/43982345178/attempts/1): SHA `178c9e2606fb086025126d6f2521098342c75773`, request `20261117.43981619657.1.defer`; API `success`. Declared coverage `full`, native `-` (`run`), hardware `skip`, record outcome `deferred`; inventory `d6ddfcee295cb66cd6b3d93a9fa32ac85423cfce`, worker `867a26e88753597e13cbd8156119fa461a24f80d`. Declared measure `-`, selector `skipped`, host `-`. Hosted diagnostics: scope `full`, tests `success`, fuzz `success`. Operator override: -.

- Snapshot admission [run 43992356652, attempt 1](https://github.com/buster14a/buster/actions/runs/43992356652/attempts/1): SHA `178c9e2606fb086025126d6f2521098342c75773`, request `20261117.43981619657.10002.admit`; API `failure`. Declared coverage `full`, native `passed` (`run`), hardware `admit`, record outcome `failed`; inventory `d6ddfcee295cb66cd6b3d93a9fa32ac85423cfce`, worker `867a26e88753597e13cbd8156119fa461a24f80d`. Declared measure `-`, selector `skipped`, host `9700X/6.18.50-2-lts/0xb404038/gcc-16.2.1/glibc_2.44/sw-b5a1fef553d0fd0e`. Hosted diagnostics: scope `plain`, tests `skipped`, fuzz `skipped`. Operator override: -. Native [job 133736140096](https://github.com/buster14a/buster/actions/runs/43992356652/job/133736140096): `failure`; started 2026-11-17T01:02:24Z; finished 2026-11-17T01:22:24Z; coverage published 2026-11-17T01:22:36Z.

- Immutable ledger: [run 43982345178, attempt 1](https://github.com/buster14a/buster/actions/runs/43982345178/attempts/1), SHA `178c9e2606fb086025126d6f2521098342c75773`, `deferred`, coverage `full`, hosted preparation.

- Immutable ledger: [run 43992356652, attempt 1](https://github.com/buster14a/buster/actions/runs/43992356652/attempts/1), SHA `178c9e2606fb086025126d6f2521098342c75773`, `failed`, coverage `full`, admitted snapshot.

## 2026-11-18 — failed

failed. Reporting grace: elapsed. Hardware deadline: 2026-11-18T07:00:00Z; reporting deadline: 2026-11-18T09:00:00Z.

Original pin: `bd197b2a6257297420e88dd07aba7948bc54b874`; [coordinator 44193911547](https://github.com/buster14a/buster/actions/runs/44193911547).

Retained admission history: 1 failed/blocked, 0 interrupted.

- Hosted preparation [run 44194828047, attempt 1](https://github.com/buster14a/buster/actions/runs/44194828047/attempts/1): SHA `bd197b2a6257297420e88dd07aba7948bc54b874`, request `20261118.44193911547.1.defer`; API `success`. Declared coverage `full`, native `-` (`run`), hardware `skip`, record outcome `deferred`; inventory `7aae3aa92838bdde49edbee9232e17d4cece25ee`, worker `fa40a4f2dccf962d6f97b4fb6d6103ab13a7fa3a`. Declared measure `-`, selector `skipped`, host `-`. Hosted diagnostics: scope `full`, tests `success`, fuzz `success`. Operator override: -.

- Snapshot admission [run 44212612100, attempt 1](https://github.com/buster14a/buster/actions/runs/44212612100/attempts/1): SHA `bd197b2a6257297420e88dd07aba7948bc54b874`, request `20261118.44193911547.10002.admit`; API `failure`. Declared coverage `full`, native `passed` (`run`), hardware `admit`, record outcome `failed`; inventory `7aae3aa92838bdde49edbee9232e17d4cece25ee`, worker `fa40a4f2dccf962d6f97b4fb6d6103ab13a7fa3a`. Declared measure `-`, selector `skipped`, host `9700X/6.18.50-2-lts/0xb404038/gcc-16.2.1/glibc_2.44/sw-b5a1fef553d0fd0e`. Hosted diagnostics: scope `plain`, tests `skipped`, fuzz `skipped`. Operator override: -. Native [job 134494693009](https://github.com/buster14a/buster/actions/runs/44212612100/job/134494693009): `failure`; started 2026-11-18T01:02:26Z; finished 2026-11-18T01:22:15Z; coverage published 2026-11-18T01:22:28Z.

- Immutable ledger: [run 44194828047, attempt 1](https://github.com/buster14a/buster/actions/runs/44194828047/attempts/1), SHA `bd197b2a6257297420e88dd07aba7948bc54b874`, `deferred`, coverage `full`, hosted preparation.

- Immutable ledger: [run 44212612100, attempt 1](https://github.com/buster14a/buster/actions/runs/44212612100/attempts/1), SHA `bd197b2a6257297420e88dd07aba7948bc54b874`, `failed`, coverage `full`, admitted snapshot.

## 2026-11-19 — complete-at-pin

on-time full native measurement. Reporting grace: elapsed. Hardware deadline: 2026-11-19T07:00:00Z; reporting deadline: 2026-11-19T09:00:00Z.

Original pin: `0c113feb16d9a08645a0bb1cd2f12c02cff7c101`; [coordinator 44412660555](https://github.com/buster14a/buster/actions/runs/44412660555).

Retained admission history: 0 failed/blocked, 0 interrupted.

- Hosted preparation [run 44413660354, attempt 1](https://github.com/buster14a/buster/actions/runs/44413660354/attempts/1): SHA `0c113feb16d9a08645a0bb1cd2f12c02cff7c101`, request `20261119.44412660555.1.defer`; API `success`. Declared coverage `full`, native `-` (`run`), hardware `skip`, record outcome `deferred`; inventory `7aae3aa92838bdde49edbee9232e17d4cece25ee`, worker `71c4a3d0c1b4c8029b44f66bd5dbc6dddd8f86e6`. Declared measure `-`, selector `skipped`, host `-`. Hosted diagnostics: scope `full`, tests `success`, fuzz `success`. Operator override: -.

- Snapshot admission [run 44433733494, attempt 1](https://github.com/buster14a/buster/actions/runs/44433733494/attempts/1): SHA `0c113feb16d9a08645a0bb1cd2f12c02cff7c101`, request `20261119.44412660555.10002.admit`; API `success`. Declared coverage `full`, native `passed` (`run`), hardware `admit`, record outcome `complete`; inventory `7aae3aa92838bdde49edbee9232e17d4cece25ee`, worker `71c4a3d0c1b4c8029b44f66bd5dbc6dddd8f86e6`. Declared measure `-`, selector `skipped`, host `9700X/6.18.50-2-lts/0xb404038/gcc-16.2.1/glibc_2.44/sw-b5a1fef553d0fd0e`. Hosted diagnostics: scope `plain`, tests `skipped`, fuzz `skipped`. Operator override: -. Native [job 135257520856](https://github.com/buster14a/buster/actions/runs/44433733494/job/135257520856): `success`; started 2026-11-19T01:02:34Z; finished 2026-11-19T01:23:22Z; coverage published 2026-11-19T01:23:32Z.

- Immutable ledger: [run 44413660354, attempt 1](https://github.com/buster14a/buster/actions/runs/44413660354/attempts/1), SHA `0c113feb16d9a08645a0bb1cd2f12c02cff7c101`, `deferred`, coverage `full`, hosted preparation.

- Immutable ledger: [run 44433733494, attempt 1](https://github.com/buster14a/buster/actions/runs/44433733494/attempts/1), SHA `0c113feb16d9a08645a0bb1cd2f12c02cff7c101`, `complete`, coverage `full`, admitted snapshot.

## 2026-11-20 — complete-at-pin

on-time full native measurement. Reporting grace: elapsed. Hardware deadline: 2026-11-20T07:00:00Z; reporting deadline: 2026-11-20T09:00:00Z.

Original pin: `903bf7ef4300ec8e70898afd734d66c3f0bd1ad3`; [coordinator 44630455254](https://github.com/buster14a/buster/actions/runs/44630455254).

Retained admission history: 0 failed/blocked, 0 interrupted.

- Hosted preparation [run 44631499209, attempt 1](https://github.com/buster14a/buster/actions/runs/44631499209/attempts/1): SHA `903bf7ef4300ec8e70898afd734d66c3f0bd1ad3`, request `20261120.44630455254.1.defer`; API `success`. Declared coverage `full`, native `-` (`run`), hardware `skip`, record outcome `deferred`; inventory `7aae3aa92838bdde49edbee9232e17d4cece25ee`, worker `71c4a3d0c1b4c8029b44f66bd5dbc6dddd8f86e6`. Declared measure `-`, selector `skipped`, host `-`. Hosted diagnostics: scope `full`, tests `success`, fuzz `success`. Operator override: -.

- Snapshot admission [run 44650577795, attempt 1](https://github.com/buster14a/buster/actions/runs/44650577795/attempts/1): SHA `903bf7ef4300ec8e70898afd734d66c3f0bd1ad3`, request `20261120.44630455254.10002.admit`; API `success`. Declared coverage `full`, native `passed` (`run`), hardware `admit`, record outcome `complete`; inventory `7aae3aa92838bdde49edbee9232e17d4cece25ee`, worker `71c4a3d0c1b4c8029b44f66bd5dbc6dddd8f86e6`. Declared measure `-`, selector `skipped`, host `9700X/6.18.50-2-lts/0xb404038/gcc-16.2.1/glibc_2.44/sw-b5a1fef553d0fd0e`. Hosted diagnostics: scope `plain`, tests `skipped`, fuzz `skipped`. Operator override: -. Native [job 136004370346](https://github.com/buster14a/buster/actions/runs/44650577795/job/136004370346): `success`; started 2026-11-20T01:02:59Z; finished 2026-11-20T01:23:51Z; coverage published 2026-11-20T01:24:02Z.

- Immutable ledger: [run 44631499209, attempt 1](https://github.com/buster14a/buster/actions/runs/44631499209/attempts/1), SHA `903bf7ef4300ec8e70898afd734d66c3f0bd1ad3`, `deferred`, coverage `full`, hosted preparation.

- Immutable ledger: [run 44650577795, attempt 1](https://github.com/buster14a/buster/actions/runs/44650577795/attempts/1), SHA `903bf7ef4300ec8e70898afd734d66c3f0bd1ad3`, `complete`, coverage `full`, admitted snapshot.

## 2026-11-21 — complete-at-pin

on-time full native measurement. Reporting grace: elapsed. Hardware deadline: 2026-11-21T07:00:00Z; reporting deadline: 2026-11-21T09:00:00Z.

Original pin: `5496131567960796b73605e15846c4b632dd8771`; [coordinator 44827141954](https://github.com/buster14a/buster/actions/runs/44827141954).

Retained admission history: 0 failed/blocked, 0 interrupted.

- Hosted preparation [run 44828148293, attempt 1](https://github.com/buster14a/buster/actions/runs/44828148293/attempts/1): SHA `5496131567960796b73605e15846c4b632dd8771`, request `20261121.44827141954.1.defer`; API `success`. Declared coverage `full`, native `-` (`run`), hardware `skip`, record outcome `deferred`; inventory `509feb5dbd28e87faa431ef999c7c52fd60f29d6`, worker `e670578e7396b26606c375f2c8fa9054e7888b4a`. Declared measure `-`, selector `skipped`, host `-`. Hosted diagnostics: scope `full`, tests `success`, fuzz `success`. Operator override: -.

- Snapshot admission [run 44847654516, attempt 1](https://github.com/buster14a/buster/actions/runs/44847654516/attempts/1): SHA `5496131567960796b73605e15846c4b632dd8771`, request `20261121.44827141954.10002.admit`; API `success`. Declared coverage `full`, native `passed` (`run`), hardware `admit`, record outcome `complete`; inventory `509feb5dbd28e87faa431ef999c7c52fd60f29d6`, worker `e670578e7396b26606c375f2c8fa9054e7888b4a`. Declared measure `-`, selector `skipped`, host `9700X/6.18.50-2-lts/0xb404038/gcc-16.2.1/glibc_2.44/sw-b5a1fef553d0fd0e`. Hosted diagnostics: scope `plain`, tests `skipped`, fuzz `skipped`. Operator override: -. Native [job 136671395054](https://github.com/buster14a/buster/actions/runs/44847654516/job/136671395054): `success`; started 2026-11-21T01:02:29Z; finished 2026-11-21T01:23:00Z; coverage published 2026-11-21T01:23:13Z.

- Immutable ledger: [run 44828148293, attempt 1](https://github.com/buster14a/buster/actions/runs/44828148293/attempts/1), SHA `5496131567960796b73605e15846c4b632dd8771`, `deferred`, coverage `full`, hosted preparation.

- Immutable ledger: [run 44847654516, attempt 1](https://github.com/buster14a/buster/actions/runs/44847654516/attempts/1), SHA `5496131567960796b73605e15846c4b632dd8771`, `complete`, coverage `full`, admitted snapshot.

## 2026-11-22 — complete-at-pin

on-time full native measurement. Reporting grace: elapsed. Hardware deadline: 2026-11-22T07:00:00Z; reporting deadline: 2026-11-22T09:00:00Z.

Original pin: `fbef2d68dfc952c269d7a2fd008220341428e727`; [coordinator 44948556966](https://github.com/buster14a/buster/actions/runs/44948556966).

Retained admission history: 0 failed/blocked, 0 interrupted.

- Hosted preparation [run 44949278275, attempt 1](https://github.com/buster14a/buster/actions/runs/44949278275/attempts/1): SHA `fbef2d68dfc952c269d7a2fd008220341428e727`, request `20261122.44948556966.1.defer`; API `success`. Declared coverage `full`, native `-` (`run`), hardware `skip`, record outcome `deferred`; inventory `4eb6600883ebebde1225a454d3608c27eab8306c`, worker `e670578e7396b26606c375f2c8fa9054e7888b4a`. Declared measure `-`, selector `skipped`, host `-`. Hosted diagnostics: scope `full`, tests `success`, fuzz `success`. Operator override: -.

- Snapshot admission [run 44969521006, attempt 1](https://github.com/buster14a/buster/actions/runs/44969521006/attempts/1): SHA `fbef2d68dfc952c269d7a2fd008220341428e727`, request `20261122.44948556966.10001.admit`; API `success`. Declared coverage `full`, native `passed` (`run`), hardware `admit`, record outcome `complete`; inventory `4eb6600883ebebde1225a454d3608c27eab8306c`, worker `e670578e7396b26606c375f2c8fa9054e7888b4a`. Declared measure `-`, selector `skipped`, host `9700X/6.18.50-2-lts/0xb404038/gcc-16.2.1/glibc_2.44/sw-b5a1fef553d0fd0e`. Hosted diagnostics: scope `plain`, tests `skipped`, fuzz `skipped`. Operator override: -. Native [job 137046121157](https://github.com/buster14a/buster/actions/runs/44969521006/job/137046121157): `success`; started 2026-11-22T01:02:49Z; finished 2026-11-22T01:23:37Z; coverage published 2026-11-22T01:23:48Z.

- Immutable ledger: [run 44949278275, attempt 1](https://github.com/buster14a/buster/actions/runs/44949278275/attempts/1), SHA `fbef2d68dfc952c269d7a2fd008220341428e727`, `deferred`, coverage `full`, hosted preparation.

- Immutable ledger: [run 44969521006, attempt 1](https://github.com/buster14a/buster/actions/runs/44969521006/attempts/1), SHA `fbef2d68dfc952c269d7a2fd008220341428e727`, `complete`, coverage `full`, admitted snapshot.

## 2026-11-23 — complete-at-pin

on-time full native measurement. Reporting grace: elapsed. Hardware deadline: 2026-11-23T07:00:00Z; reporting deadline: 2026-11-23T09:00:00Z.

Original pin: `16ed0534fa454fb7f6ca2f8ab21537f7dde672ca`; [coordinator 45069531920](https://github.com/buster14a/buster/actions/runs/45069531920).

Retained admission history: 0 failed/blocked, 0 interrupted.

- Hosted preparation [run 45070398498, attempt 1](https://github.com/buster14a/buster/actions/runs/45070398498/attempts/1): SHA `16ed0534fa454fb7f6ca2f8ab21537f7dde672ca`, request `20261123.45069531920.1.defer`; API `success`. Declared coverage `full`, native `-` (`run`), hardware `skip`, record outcome `deferred`; inventory `ae80cbb940e458a14261f785d52d75282c3d3153`, worker `9a4736a3fbd6a015832e665ec909e8934b20b140`. Declared measure `-`, selector `skipped`, host `-`. Hosted diagnostics: scope `full`, tests `success`, fuzz `success`. Operator override: -.

- Snapshot admission [run 45092455320, attempt 1](https://github.com/buster14a/buster/actions/runs/45092455320/attempts/1): SHA `16ed0534fa454fb7f6ca2f8ab21537f7dde672ca`, request `20261123.45069531920.10001.admit`; API `success`. Declared coverage `full`, native `passed` (`run`), hardware `admit`, record outcome `complete`; inventory `ae80cbb940e458a14261f785d52d75282c3d3153`, worker `9a4736a3fbd6a015832e665ec909e8934b20b140`. Declared measure `-`, selector `skipped`, host `9700X/6.18.50-2-lts/0xb404038/gcc-16.2.1/glibc_2.44/sw-b5a1fef553d0fd0e`. Hosted diagnostics: scope `plain`, tests `skipped`, fuzz `skipped`. Operator override: -. Native [job 137425016720](https://github.com/buster14a/buster/actions/runs/45092455320/job/137425016720): `success`; started 2026-11-23T01:05:13Z; finished 2026-11-23T01:27:19Z; coverage published 2026-11-23T01:27:29Z.

- Immutable ledger: [run 45070398498, attempt 1](https://github.com/buster14a/buster/actions/runs/45070398498/attempts/1), SHA `16ed0534fa454fb7f6ca2f8ab21537f7dde672ca`, `deferred`, coverage `full`, hosted preparation.

- Immutable ledger: [run 45092455320, attempt 1](https://github.com/buster14a/buster/actions/runs/45092455320/attempts/1), SHA `16ed0534fa454fb7f6ca2f8ab21537f7dde672ca`, `complete`, coverage `full`, admitted snapshot.

## 2026-11-24 — failed

failed. Reporting grace: elapsed. Hardware deadline: 2026-11-24T07:00:00Z; reporting deadline: 2026-11-24T09:00:00Z.

Original pin: `b7d0b5edff73852852f0664c07fab61b00cad378`; [coordinator 45247627546](https://github.com/buster14a/buster/actions/runs/45247627546).

Retained admission history: 1 failed/blocked, 0 interrupted.

- Hosted preparation [run 45265215463, attempt 1](https://github.com/buster14a/buster/actions/runs/45265215463/attempts/1): SHA `b7d0b5edff73852852f0664c07fab61b00cad378`, request `20261124.45247627546.1.defer`; API `success`. Declared coverage `full`, native `-` (`run`), hardware `skip`, record outcome `deferred`; inventory `097848934ac022eedea39acdd423051fabaa960a`, worker `954c529d4d3f37c162e40a5b69be28a1c7327968`. Declared measure `-`, selector `skipped`, host `-`. Hosted diagnostics: scope `full`, tests `success`, fuzz `success`. Operator override: -.

- Snapshot admission [run 45302644116, attempt 1](https://github.com/buster14a/buster/actions/runs/45302644116/attempts/1): SHA `b7d0b5edff73852852f0664c07fab61b00cad378`, request `20261124.45247627546.10001.admit`; API `failure`. Declared coverage `full`, native `passed` (`run`), hardware `admit`, record outcome `failed`; inventory `097848934ac022eedea39acdd423051fabaa960a`, worker `954c529d4d3f37c162e40a5b69be28a1c7327968`. Declared measure `-`, selector `skipped`, host `9700X/6.18.50-2-lts/0xb404038/gcc-16.2.1/glibc_2.44/sw-b5a1fef553d0fd0e`. Hosted diagnostics: scope `plain`, tests `skipped`, fuzz `skipped`. Operator override: -. Native [job 138138926142](https://github.com/buster14a/buster/actions/runs/45302644116/job/138138926142): `failure`; started 2026-11-24T01:08:12Z; finished 2026-11-24T01:15:30Z; coverage published 2026-11-24T01:15:40Z.

- Immutable ledger: [run 45265215463, attempt 1](https://github.com/buster14a/buster/actions/runs/45265215463/attempts/1), SHA `b7d0b5edff73852852f0664c07fab61b00cad378`, `deferred`, coverage `full`, hosted preparation.

- Immutable ledger: [run 45302644116, attempt 1](https://github.com/buster14a/buster/actions/runs/45302644116/attempts/1), SHA `b7d0b5edff73852852f0664c07fab61b00cad378`, `failed`, coverage `full`, admitted snapshot.

## 2026-11-25 — failed

blocked-native. Reporting grace: elapsed. Hardware deadline: 2026-11-25T07:00:00Z; reporting deadline: 2026-11-25T09:00:00Z.

Original pin: `1c5287c369e48d6d29519350d74e029fb7f65d51`; [coordinator 45513326481](https://github.com/buster14a/buster/actions/runs/45513326481).

Retained admission history: 1 failed/blocked, 0 interrupted.

- Hosted preparation [run 45514049146, attempt 1](https://github.com/buster14a/buster/actions/runs/45514049146/attempts/1): SHA `1c5287c369e48d6d29519350d74e029fb7f65d51`, request `20261125.45513326481.1.defer`; API `success`. Declared coverage `full`, native `-` (`run`), hardware `skip`, record outcome `deferred`; inventory `c2486b3bd1602f12edbd9b3ce601c9021a984e09`, worker `2a6761880e7b202ef9220f3b710b8b585dbf91a1`. Declared measure `-`, selector `skipped`, host `-`. Hosted diagnostics: scope `full`, tests `success`, fuzz `success`. Operator override: -.

- Snapshot admission [run 45522673652, attempt 1](https://github.com/buster14a/buster/actions/runs/45522673652/attempts/1): SHA `1c5287c369e48d6d29519350d74e029fb7f65d51`, request `20261125.45513326481.10001.admit`; API `failure`. Declared coverage `full`, native `started` (`run`), hardware `admit`, record outcome `blocked-native`; inventory `c2486b3bd1602f12edbd9b3ce601c9021a984e09`, worker `2a6761880e7b202ef9220f3b710b8b585dbf91a1`. Declared measure `-`, selector `skipped`, host `9700X/6.18.50-2-lts/0xb404038/gcc-16.2.1/glibc_2.44/sw-b5a1fef553d0fd0e`. Hosted diagnostics: scope `plain`, tests `skipped`, fuzz `skipped`. Operator override: -. Native [job 138898382844](https://github.com/buster14a/buster/actions/runs/45522673652/job/138898382844): `failure`; started 2026-11-25T01:02:35Z; finished 2026-11-25T01:08:24Z; coverage published 2026-11-25T01:08:37Z.

- Immutable ledger: [run 45514049146, attempt 1](https://github.com/buster14a/buster/actions/runs/45514049146/attempts/1), SHA `1c5287c369e48d6d29519350d74e029fb7f65d51`, `deferred`, coverage `full`, hosted preparation.

- Immutable ledger: [run 45522673652, attempt 1](https://github.com/buster14a/buster/actions/runs/45522673652/attempts/1), SHA `1c5287c369e48d6d29519350d74e029fb7f65d51`, `blocked-native`, coverage `full`, admitted snapshot.

## 2026-11-26 — failed

blocked-native. Reporting grace: elapsed. Hardware deadline: 2026-11-26T07:00:00Z; reporting deadline: 2026-11-26T09:00:00Z.

Original pin: `86427a9f58dd361b17823ce5d29efb20f5d2d712`; [coordinator 45722352694](https://github.com/buster14a/buster/actions/runs/45722352694).

Retained admission history: 1 failed/blocked, 0 interrupted.

- Hosted preparation [run 45723116286, attempt 1](https://github.com/buster14a/buster/actions/runs/45723116286/attempts/1): SHA `86427a9f58dd361b17823ce5d29efb20f5d2d712`, request `20261126.45722352694.1.defer`; API `success`. Declared coverage `full`, native `-` (`run`), hardware `skip`, record outcome `deferred`; inventory `45cc17401ff61580a6c084ac121fc27b057cfc35`, worker `2a6761880e7b202ef9220f3b710b8b585dbf91a1`. Declared measure `-`, selector `skipped`, host `-`. Hosted diagnostics: scope `full`, tests `success`, fuzz `success`. Operator override: -.

- Snapshot admission [run 45732894905, attempt 1](https://github.com/buster14a/buster/actions/runs/45732894905/attempts/1): SHA `86427a9f58dd361b17823ce5d29efb20f5d2d712`, request `20261126.45722352694.10001.admit`; API `failure`. Declared coverage `full`, native `started` (`run`), hardware `admit`, record outcome `blocked-native`; inventory `45cc17401ff61580a6c084ac121fc27b057cfc35`, worker `2a6761880e7b202ef9220f3b710b8b585dbf91a1`. Declared measure `-`, selector `skipped`, host `9700X/6.18.50-2-lts/0xb404038/gcc-16.2.1/glibc_2.44/sw-b5a1fef553d0fd0e`. Hosted diagnostics: scope `plain`, tests `skipped`, fuzz `skipped`. Operator override: -. Native [job 139619187369](https://github.com/buster14a/buster/actions/runs/45732894905/job/139619187369): `failure`; started 2026-11-26T01:02:18Z; finished 2026-11-26T01:08:13Z; coverage published 2026-11-26T01:08:24Z.

- Immutable ledger: [run 45723116286, attempt 1](https://github.com/buster14a/buster/actions/runs/45723116286/attempts/1), SHA `86427a9f58dd361b17823ce5d29efb20f5d2d712`, `deferred`, coverage `full`, hosted preparation.

- Immutable ledger: [run 45732894905, attempt 1](https://github.com/buster14a/buster/actions/runs/45732894905/attempts/1), SHA `86427a9f58dd361b17823ce5d29efb20f5d2d712`, `blocked-native`, coverage `full`, admitted snapshot.

## 2026-11-27 — failed

blocked-native. Reporting grace: elapsed. Hardware deadline: 2026-11-27T07:00:00Z; reporting deadline: 2026-11-27T09:00:00Z.

Original pin: `a62529650c38e6669fcf412b54b997ae610f6247`; [coordinator 45912641971](https://github.com/buster14a/buster/actions/runs/45912641971).

Retained admission history: 1 failed/blocked, 0 interrupted.

- Hosted preparation [run 45913314248, attempt 1](https://github.com/buster14a/buster/actions/runs/45913314248/attempts/1): SHA `a62529650c38e6669fcf412b54b997ae610f6247`, request `20261127.45912641971.1.defer`; API `success`. Declared coverage `full`, native `-` (`run`), hardware `skip`, record outcome `deferred`; inventory `534681b02e192a2f08d83ca41ffa397c36b723e0`, worker `2a6761880e7b202ef9220f3b710b8b585dbf91a1`. Declared measure `-`, selector `skipped`, host `-`. Hosted diagnostics: scope `full`, tests `success`, fuzz `success`. Operator override: -.

- Snapshot admission [run 45920191862, attempt 1](https://github.com/buster14a/buster/actions/runs/45920191862/attempts/1): SHA `a62529650c38e6669fcf412b54b997ae610f6247`, request `20261127.45912641971.10001.admit`; API `failure`. Declared coverage `full`, native `started` (`run`), hardware `admit`, record outcome `blocked-native`; inventory `534681b02e192a2f08d83ca41ffa397c36b723e0`, worker `2a6761880e7b202ef9220f3b710b8b585dbf91a1`. Declared measure `-`, selector `skipped`, host `9700X/6.18.50-2-lts/0xb404038/gcc-16.2.1/glibc_2.44/sw-b5a1fef553d0fd0e`. Hosted diagnostics: scope `plain`, tests `skipped`, fuzz `skipped`. Operator override: -. Native [job 140248973936](https://github.com/buster14a/buster/actions/runs/45920191862/job/140248973936): `failure`; started 2026-11-27T01:02:29Z; finished 2026-11-27T01:08:40Z; coverage published 2026-11-27T01:08:53Z.

- Immutable ledger: [run 45913314248, attempt 1](https://github.com/buster14a/buster/actions/runs/45913314248/attempts/1), SHA `a62529650c38e6669fcf412b54b997ae610f6247`, `deferred`, coverage `full`, hosted preparation.

- Immutable ledger: [run 45920191862, attempt 1](https://github.com/buster14a/buster/actions/runs/45920191862/attempts/1), SHA `a62529650c38e6669fcf412b54b997ae610f6247`, `blocked-native`, coverage `full`, admitted snapshot.

## 2026-11-28 — interrupted

snapshot attempt cancelled or timed out. Reporting grace: elapsed. Hardware deadline: 2026-11-28T07:00:00Z; reporting deadline: 2026-11-28T09:00:00Z.

Original pin: `cc7d4ffb449c1f57d8d867c2ad2bf6dc6bfebc7f`; [coordinator 46082138319](https://github.com/buster14a/buster/actions/runs/46082138319).

Retained admission history: 0 failed/blocked, 1 interrupted.

- Hosted preparation [run 46082738754, attempt 1](https://github.com/buster14a/buster/actions/runs/46082738754/attempts/1): SHA `cc7d4ffb449c1f57d8d867c2ad2bf6dc6bfebc7f`, request `20261128.46082138319.1.defer`; API `success`. Declared coverage `full`, native `-` (`run`), hardware `skip`, record outcome `deferred`; inventory `4160533ecdcf1a921c73440f34418acb0df77428`, worker `9d01164564ca3568a6b947ac756405ac789adc05`. Declared measure `-`, selector `skipped`, host `-`. Hosted diagnostics: scope `full`, tests `success`, fuzz `success`. Operator override: -.

- Snapshot admission [run 46090988528, attempt 1](https://github.com/buster14a/buster/actions/runs/46090988528/attempts/1): SHA `cc7d4ffb449c1f57d8d867c2ad2bf6dc6bfebc7f`, request `20261128.46082138319.10001.admit`; API `cancelled`. Declared coverage `full`, native `-` (`run`), hardware `admit`, record outcome `interrupted`; inventory `4160533ecdcf1a921c73440f34418acb0df77428`, worker `9d01164564ca3568a6b947ac756405ac789adc05`. Declared measure `-`, selector `skipped`, host `-`. Hosted diagnostics: scope `plain`, tests `skipped`, fuzz `skipped`. Operator override: -. Native [job 140811717550](https://github.com/buster14a/buster/actions/runs/46090988528/job/140811717550): `cancelled`; started 2026-11-28T01:02:11Z; finished 2026-11-28T01:32:11Z; coverage published 2026-11-28T01:32:26Z.

- Immutable ledger: [run 46082738754, attempt 1](https://github.com/buster14a/buster/actions/runs/46082738754/attempts/1), SHA `cc7d4ffb449c1f57d8d867c2ad2bf6dc6bfebc7f`, `deferred`, coverage `full`, hosted preparation.

- Immutable ledger: [run 46090988528, attempt 1](https://github.com/buster14a/buster/actions/runs/46090988528/attempts/1), SHA `cc7d4ffb449c1f57d8d867c2ad2bf6dc6bfebc7f`, `interrupted`, coverage `full`, admitted snapshot.

## 2026-11-29 — failed

blocked-native. Reporting grace: elapsed. Hardware deadline: 2026-11-29T07:00:00Z; reporting deadline: 2026-11-29T09:00:00Z.

Original pin: `7629bd5331e160143df6def97758d7ce2ec22d5d`; [coordinator 46194932192](https://github.com/buster14a/buster/actions/runs/46194932192).

Retained admission history: 1 failed/blocked, 0 interrupted.

- Hosted preparation [run 46195471911, attempt 1](https://github.com/buster14a/buster/actions/runs/46195471911/attempts/1): SHA `7629bd5331e160143df6def97758d7ce2ec22d5d`, request `20261129.46194932192.1.defer`; API `success`. Declared coverage `full`, native `-` (`run`), hardware `skip`, record outcome `deferred`; inventory `4160533ecdcf1a921c73440f34418acb0df77428`, worker `9d01164564ca3568a6b947ac756405ac789adc05`. Declared measure `-`, selector `skipped`, host `-`. Hosted diagnostics: scope `full`, tests `success`, fuzz `success`. Operator override: -.

- Snapshot admission [run 46209245303, attempt 1](https://github.com/buster14a/buster/actions/runs/46209245303/attempts/1): SHA `7629bd5331e160143df6def97758d7ce2ec22d5d`, request `20261129.46194932192.10001.admit`; API `failure`. Declared coverage `full`, native `started` (`run`), hardware `admit`, record outcome `blocked-native`; inventory `4160533ecdcf1a921c73440f34418acb0df77428`, worker `9d01164564ca3568a6b947ac756405ac789adc05`. Declared measure `-`, selector `skipped`, host `9700X/6.18.50-2-lts/0xb404038/gcc-16.2.1/glibc_2.44/sw-b5a1fef553d0fd0e`. Hosted diagnostics: scope `plain`, tests `skipped`, fuzz `skipped`. Operator override: -. Native [job 141179091182](https://github.com/buster14a/buster/actions/runs/46209245303/job/141179091182): `failure`; started 2026-11-29T01:02:31Z; finished 2026-11-29T01:20:49Z; coverage published 2026-11-29T01:21:02Z.

- Immutable ledger: [run 46195471911, attempt 1](https://github.com/buster14a/buster/actions/runs/46195471911/attempts/1), SHA `7629bd5331e160143df6def97758d7ce2ec22d5d`, `deferred`, coverage `full`, hosted preparation.

- Immutable ledger: [run 46209245303, attempt 1](https://github.com/buster14a/buster/actions/runs/46209245303/attempts/1), SHA `7629bd5331e160143df6def97758d7ce2ec22d5d`, `blocked-native`, coverage `full`, admitted snapshot.

## 2026-11-30 — failed

blocked-native. Reporting grace: elapsed. Hardware deadline: 2026-11-30T07:00:00Z; reporting deadline: 2026-11-30T09:00:00Z.

Original pin: `3c81242b768e3f2a17ae180aee1c2600aff2b26b`; [coordinator 46315947836](https://github.com/buster14a/buster/actions/runs/46315947836).

Retained admission history: 1 failed/blocked, 0 interrupted.

- Hosted preparation [run 46316932875, attempt 1](https://github.com/buster14a/buster/actions/runs/46316932875/attempts/1): SHA `3c81242b768e3f2a17ae180aee1c2600aff2b26b`, request `20261130.46315947836.1.defer`; API `success`. Declared coverage `full`, native `-` (`run`), hardware `skip`, record outcome `deferred`; inventory `efeb8737be0c158f35ee816899223876d583ce88`, worker `9d01164564ca3568a6b947ac756405ac789adc05`. Declared measure `-`, selector `skipped`, host `-`. Hosted diagnostics: scope `full`, tests `success`, fuzz `success`. Operator override: -.

- Snapshot admission [run 46332536218, attempt 1](https://github.com/buster14a/buster/actions/runs/46332536218/attempts/1): SHA `3c81242b768e3f2a17ae180aee1c2600aff2b26b`, request `20261130.46315947836.10001.admit`; API `failure`. Declared coverage `full`, native `started` (`run`), hardware `admit`, record outcome `blocked-native`; inventory `efeb8737be0c158f35ee816899223876d583ce88`, worker `9d01164564ca3568a6b947ac756405ac789adc05`. Declared measure `-`, selector `skipped`, host `9700X/6.18.50-2-lts/0xb404038/gcc-16.2.1/glibc_2.44/sw-b5a1fef553d0fd0e`. Hosted diagnostics: scope `plain`, tests `skipped`, fuzz `skipped`. Operator override: -. Native [job 141565568595](https://github.com/buster14a/buster/actions/runs/46332536218/job/141565568595): `failure`; started 2026-11-30T01:03:47Z; finished 2026-11-30T01:11:15Z; coverage published 2026-11-30T01:11:26Z.

- Immutable ledger: [run 46316932875, attempt 1](https://github.com/buster14a/buster/actions/runs/46316932875/attempts/1), SHA `3c81242b768e3f2a17ae180aee1c2600aff2b26b`, `deferred`, coverage `full`, hosted preparation.

- Immutable ledger: [run 46332536218, attempt 1](https://github.com/buster14a/buster/actions/runs/46332536218/attempts/1), SHA `3c81242b768e3f2a17ae180aee1c2600aff2b26b`, `blocked-native`, coverage `full`, admitted snapshot.

## 2026-12-01 — complete-at-pin

on-time full native measurement. Reporting grace: elapsed. Hardware deadline: 2026-12-01T07:00:00Z; reporting deadline: 2026-12-01T09:00:00Z.

Original pin: `ecfef4b6a1a3f03d1d9868d52af33d8b1708a156`; [coordinator 46505106745](https://github.com/buster14a/buster/actions/runs/46505106745).

Retained admission history: 0 failed/blocked, 0 interrupted.

- Hosted preparation [run 46512014028, attempt 1](https://github.com/buster14a/buster/actions/runs/46512014028/attempts/1): SHA `ecfef4b6a1a3f03d1d9868d52af33d8b1708a156`, request `20261201.46505106745.1.defer`; API `success`. Declared coverage `full`, native `-` (`run`), hardware `skip`, record outcome `deferred`; inventory `be4d211db3de9b7e02fbbae939ad029ec536ec7a`, worker `c9ed78ed9191ac97f2d0242e54faea7a61f32347`. Declared measure `-`, selector `skipped`, host `-`. Hosted diagnostics: scope `full`, tests `success`, fuzz `success`. Operator override: -.

- Snapshot admission [run 46550395145, attempt 1](https://github.com/buster14a/buster/actions/runs/46550395145/attempts/1): SHA `ecfef4b6a1a3f03d1d9868d52af33d8b1708a156`, request `20261201.46505106745.10001.admit`; API `success`. Declared coverage `full`, native `passed` (`run`), hardware `admit`, record outcome `complete`; inventory `be4d211db3de9b7e02fbbae939ad029ec536ec7a`, worker `c9ed78ed9191ac97f2d0242e54faea7a61f32347`. Declared measure `-`, selector `skipped`, host `9700X/6.18.50-2-lts/0xb404038/gcc-16.2.1/glibc_2.44/sw-b5a1fef553d0fd0e`. Hosted diagnostics: scope `plain`, tests `skipped`, fuzz `skipped`. Operator override: -. Native [job 142312200914](https://github.com/buster14a/buster/actions/runs/46550395145/job/142312200914): `success`; started 2026-12-01T01:05:10Z; finished 2026-12-01T01:26:48Z; coverage published 2026-12-01T01:27:05Z.

- Immutable ledger: [run 46512014028, attempt 1](https://github.com/buster14a/buster/actions/runs/46512014028/attempts/1), SHA `ecfef4b6a1a3f03d1d9868d52af33d8b1708a156`, `deferred`, coverage `full`, hosted preparation.

- Immutable ledger: [run 46550395145, attempt 1](https://github.com/buster14a/buster/actions/runs/46550395145/attempts/1), SHA `ecfef4b6a1a3f03d1d9868d52af33d8b1708a156`, `complete`, coverage `full`, admitted snapshot.

## 2026-12-02 — failed

blocked-native. Reporting grace: elapsed. Hardware deadline: 2026-12-02T07:00:00Z; reporting deadline: 2026-12-02T09:00:00Z.

Original pin: `18f6be70c481a07ceaa4bf20ebbf283164c51a0e`; [coordinator 46741862137](https://github.com/buster14a/buster/actions/runs/46741862137).

Retained admission history: 1 failed/blocked, 0 interrupted.

- Hosted preparation [run 46744521426, attempt 1](https://github.com/buster14a/buster/actions/runs/46744521426/attempts/1): SHA `18f6be70c481a07ceaa4bf20ebbf283164c51a0e`, request `20261202.46741862137.1.defer`; API `success`. Declared coverage `full`, native `-` (`run`), hardware `skip`, record outcome `deferred`; inventory `7ff711bfd3d8fc3a3e02e6a305dde46c025b1437`, worker `59cc36b25a43ad13097d7f55e893bbec0d4c2890`. Declared measure `-`, selector `skipped`, host `-`. Hosted diagnostics: scope `full`, tests `success`, fuzz `success`. Operator override: -.

- Snapshot admission [run 46784508430, attempt 1](https://github.com/buster14a/buster/actions/runs/46784508430/attempts/1): SHA `18f6be70c481a07ceaa4bf20ebbf283164c51a0e`, request `20261202.46741862137.10001.admit`; API `failure`. Declared coverage `full`, native `started` (`run`), hardware `admit`, record outcome `blocked-native`; inventory `7ff711bfd3d8fc3a3e02e6a305dde46c025b1437`, worker `59cc36b25a43ad13097d7f55e893bbec0d4c2890`. Declared measure `-`, selector `skipped`, host `9700X/6.18.50-2-lts/0xb404038/gcc-16.2.1/glibc_2.44/sw-5de23515e945f0a3`. Hosted diagnostics: scope `plain`, tests `skipped`, fuzz `skipped`. Operator override: -. Native [job 143131240190](https://github.com/buster14a/buster/actions/runs/46784508430/job/143131240190): `failure`; started 2026-12-02T01:07:11Z; finished 2026-12-02T01:13:39Z; coverage published 2026-12-02T01:14:06Z.

- Immutable ledger: [run 46744521426, attempt 1](https://github.com/buster14a/buster/actions/runs/46744521426/attempts/1), SHA `18f6be70c481a07ceaa4bf20ebbf283164c51a0e`, `deferred`, coverage `full`, hosted preparation.

- Immutable ledger: [run 46784508430, attempt 1](https://github.com/buster14a/buster/actions/runs/46784508430/attempts/1), SHA `18f6be70c481a07ceaa4bf20ebbf283164c51a0e`, `blocked-native`, coverage `full`, admitted snapshot.

## 2026-12-03 — failed

failed. Reporting grace: elapsed. Hardware deadline: 2026-12-03T07:00:00Z; reporting deadline: 2026-12-03T09:00:00Z.

Original pin: `8a4e608b67542a2002d4af9ec4dec5025459d91a`; [coordinator 46986909579](https://github.com/buster14a/buster/actions/runs/46986909579).

Retained admission history: 1 failed/blocked, 0 interrupted.

- Hosted preparation [run 46988030999, attempt 1](https://github.com/buster14a/buster/actions/runs/46988030999/attempts/1): SHA `8a4e608b67542a2002d4af9ec4dec5025459d91a`, request `20261203.46986909579.1.defer`; API `success`. Declared coverage `full`, native `-` (`run`), hardware `skip`, record outcome `deferred`; inventory `295d087cf3153041c95b32dfedc29d745b784a8e`, worker `59cc36b25a43ad13097d7f55e893bbec0d4c2890`. Declared measure `-`, selector `skipped`, host `-`. Hosted diagnostics: scope `full`, tests `success`, fuzz `success`. Operator override: -.

- Snapshot admission [run 47008737737, attempt 1](https://github.com/buster14a/buster/actions/runs/47008737737/attempts/1): SHA `8a4e608b67542a2002d4af9ec4dec5025459d91a`, request `20261203.46986909579.10001.admit`; API `failure`. Declared coverage `full`, native `passed` (`run`), hardware `admit`, record outcome `failed`; inventory `295d087cf3153041c95b32dfedc29d745b784a8e`, worker `59cc36b25a43ad13097d7f55e893bbec0d4c2890`. Declared measure `-`, selector `skipped`, host `9700X/6.18.50-2-lts/0xb404038/gcc-16.2.1/glibc_2.44/sw-5de23515e945f0a3`. Hosted diagnostics: scope `plain`, tests `skipped`, fuzz `skipped`. Operator override: -. Native [job 143921127105](https://github.com/buster14a/buster/actions/runs/47008737737/job/143921127105): `failure`; started 2026-12-03T01:07:08Z; finished 2026-12-03T01:36:47Z; coverage published 2026-12-03T01:37:18Z.

- Immutable ledger: [run 46988030999, attempt 1](https://github.com/buster14a/buster/actions/runs/46988030999/attempts/1), SHA `8a4e608b67542a2002d4af9ec4dec5025459d91a`, `deferred`, coverage `full`, hosted preparation.

- Immutable ledger: [run 47008737737, attempt 1](https://github.com/buster14a/buster/actions/runs/47008737737/attempts/1), SHA `8a4e608b67542a2002d4af9ec4dec5025459d91a`, `failed`, coverage `full`, admitted snapshot.

## 2026-12-04 — interrupted

snapshot attempt cancelled or timed out. Reporting grace: elapsed. Hardware deadline: 2026-12-04T07:00:00Z; reporting deadline: 2026-12-04T09:00:00Z.

Original pin: `7d4764aaa82783d306c30d29775e02d2f038dc8b`; [coordinator 47192763741](https://github.com/buster14a/buster/actions/runs/47192763741).

Retained admission history: 1 failed/blocked, 0 interrupted.

- Hosted preparation [run 47202517261, attempt 1](https://github.com/buster14a/buster/actions/runs/47202517261/attempts/1): SHA `7d4764aaa82783d306c30d29775e02d2f038dc8b`, request `20261204.47192763741.1.defer`; API `success`. Declared coverage `full`, native `-` (`run`), hardware `skip`, record outcome `deferred`; inventory `4e166d8563ed9df6a1615ceadb8101cf07dbcde0`, worker `ac9468f5d5dfc9ccb8259fbf51198a9af572e8c7`. Declared measure `-`, selector `skipped`, host `-`. Hosted diagnostics: scope `full`, tests `success`, fuzz `success`. Operator override: -.

- Snapshot admission [run 47240360263, attempt 1](https://github.com/buster14a/buster/actions/runs/47240360263/attempts/1): SHA `7d4764aaa82783d306c30d29775e02d2f038dc8b`, request `20261204.47192763741.10001.admit`; API `cancelled`. Declared coverage `full`, native `passed` (`run`), hardware `admit`, record outcome `failed`; inventory `4e166d8563ed9df6a1615ceadb8101cf07dbcde0`, worker `ac9468f5d5dfc9ccb8259fbf51198a9af572e8c7`. Declared measure `-`, selector `skipped`, host `9700X/6.18.50-2-lts/0xb404038/gcc-16.2.1/glibc_2.44/sw-5de23515e945f0a3`. Hosted diagnostics: scope `plain`, tests `success`, fuzz `skipped`. Operator override: -. Native [job 144761651346](https://github.com/buster14a/buster/actions/runs/47240360263/job/144761651346): `failure`; started 2026-12-04T02:11:15Z; finished 2026-12-04T02:31:08Z; coverage published 2026-12-04T02:31:35Z.

- Immutable ledger: [run 47202517261, attempt 1](https://github.com/buster14a/buster/actions/runs/47202517261/attempts/1), SHA `7d4764aaa82783d306c30d29775e02d2f038dc8b`, `deferred`, coverage `full`, hosted preparation.

- Immutable ledger: [run 47240360263, attempt 1](https://github.com/buster14a/buster/actions/runs/47240360263/attempts/1), SHA `7d4764aaa82783d306c30d29775e02d2f038dc8b`, `failed`, coverage `full`, admitted snapshot.

## 2026-12-05 — failed

failed. Reporting grace: elapsed. Hardware deadline: 2026-12-05T07:00:00Z; reporting deadline: 2026-12-05T09:00:00Z.

Original pin: `8ebde6365bbff4d62e38be1996b6e87b2ec5bd7d`; [coordinator 47438083654](https://github.com/buster14a/buster/actions/runs/47438083654).

Retained admission history: 1 failed/blocked, 0 interrupted.

- Hosted preparation [run 47438481099, attempt 1](https://github.com/buster14a/buster/actions/runs/47438481099/attempts/1): SHA `8ebde6365bbff4d62e38be1996b6e87b2ec5bd7d`, request `20261205.47438083654.1.defer`; API `success`. Declared coverage `full`, native `-` (`run`), hardware `skip`, record outcome `deferred`; inventory `4e166d8563ed9df6a1615ceadb8101cf07dbcde0`, worker `ac9468f5d5dfc9ccb8259fbf51198a9af572e8c7`. Declared measure `-`, selector `skipped`, host `-`. Hosted diagnostics: scope `full`, tests `success`, fuzz `success`. Operator override: -.

- Snapshot admission [run 47458557295, attempt 1](https://github.com/buster14a/buster/actions/runs/47458557295/attempts/1): SHA `8ebde6365bbff4d62e38be1996b6e87b2ec5bd7d`, request `20261205.47438083654.10001.admit`; API `failure`. Declared coverage `full`, native `passed` (`run`), hardware `admit`, record outcome `failed`; inventory `4e166d8563ed9df6a1615ceadb8101cf07dbcde0`, worker `ac9468f5d5dfc9ccb8259fbf51198a9af572e8c7`. Declared measure `-`, selector `skipped`, host `9700X/6.18.50-2-lts/0xb404038/gcc-16.2.1/glibc_2.44/sw-5de23515e945f0a3`. Hosted diagnostics: scope `plain`, tests `skipped`, fuzz `skipped`. Operator override: -. Native [job 145478359460](https://github.com/buster14a/buster/actions/runs/47458557295/job/145478359460): `failure`; started 2026-12-05T01:02:19Z; finished 2026-12-05T01:23:19Z; coverage published 2026-12-05T01:23:48Z.

- Immutable ledger: [run 47438481099, attempt 1](https://github.com/buster14a/buster/actions/runs/47438481099/attempts/1), SHA `8ebde6365bbff4d62e38be1996b6e87b2ec5bd7d`, `deferred`, coverage `full`, hosted preparation.

- Immutable ledger: [run 47458557295, attempt 1](https://github.com/buster14a/buster/actions/runs/47458557295/attempts/1), SHA `8ebde6365bbff4d62e38be1996b6e87b2ec5bd7d`, `failed`, coverage `full`, admitted snapshot.

## 2026-12-06 — failed

failed. Reporting grace: elapsed. Hardware deadline: 2026-12-06T07:00:00Z; reporting deadline: 2026-12-06T09:00:00Z.

Original pin: `4ac7e36c01fe3b3a02ea77ece437644f899e83c1`; [coordinator 47575815539](https://github.com/buster14a/buster/actions/runs/47575815539).

Retained admission history: 1 failed/blocked, 0 interrupted.

- Hosted preparation [run 47576573679, attempt 1](https://github.com/buster14a/buster/actions/runs/47576573679/attempts/1): SHA `4ac7e36c01fe3b3a02ea77ece437644f899e83c1`, request `20261206.47575815539.1.defer`; API `success`. Declared coverage `full`, native `-` (`run`), hardware `skip`, record outcome `deferred`; inventory `f142391cc10cccd5e7b6379bcc659a8d7c9fbf91`, worker `6efcc94d40ccc05759b52d34b5e5f95fd9c2fba3`. Declared measure `-`, selector `skipped`, host `-`. Hosted diagnostics: scope `full`, tests `success`, fuzz `success`. Operator override: -.

- Snapshot admission [run 47590981971, attempt 1](https://github.com/buster14a/buster/actions/runs/47590981971/attempts/1): SHA `4ac7e36c01fe3b3a02ea77ece437644f899e83c1`, request `20261206.47575815539.10001.admit`; API `failure`. Declared coverage `full`, native `-` (`run`), hardware `admit`, record outcome `failed`; inventory `f142391cc10cccd5e7b6379bcc659a8d7c9fbf91`, worker `6efcc94d40ccc05759b52d34b5e5f95fd9c2fba3`. Declared measure `-`, selector `skipped`, host `9700X/6.18.50-2-lts/0xb404038/gcc-16.2.1/glibc_2.44/sw-5de23515e945f0a3`. Hosted diagnostics: scope `plain`, tests `skipped`, fuzz `skipped`. Operator override: -. Native [job 145897324074](https://github.com/buster14a/buster/actions/runs/47590981971/job/145897324074): `failure`; started 2026-12-06T01:03:32Z; finished 2026-12-06T01:12:34Z; coverage published 2026-12-06T01:13:05Z.

- Immutable ledger: [run 47576573679, attempt 1](https://github.com/buster14a/buster/actions/runs/47576573679/attempts/1), SHA `4ac7e36c01fe3b3a02ea77ece437644f899e83c1`, `deferred`, coverage `full`, hosted preparation.

- Immutable ledger: [run 47590981971, attempt 1](https://github.com/buster14a/buster/actions/runs/47590981971/attempts/1), SHA `4ac7e36c01fe3b3a02ea77ece437644f899e83c1`, `failed`, coverage `full`, admitted snapshot.

## 2026-12-07 — failed

failed. Reporting grace: elapsed. Hardware deadline: 2026-12-07T07:00:00Z; reporting deadline: 2026-12-07T09:00:00Z.

Original pin: `8abd0cf944f04d154dda1ec1ad7e4330fe7153db`; [coordinator 47709455350](https://github.com/buster14a/buster/actions/runs/47709455350).

Retained admission history: 1 failed/blocked, 0 interrupted.

- Hosted preparation [run 47709881597, attempt 1](https://github.com/buster14a/buster/actions/runs/47709881597/attempts/1): SHA `8abd0cf944f04d154dda1ec1ad7e4330fe7153db`, request `20261207.47709455350.1.defer`; API `success`. Declared coverage `full`, native `-` (`run`), hardware `skip`, record outcome `deferred`; inventory `a8815def33fd302e92b18ff8b88f89b1d83e83b0`, worker `5c5ef51e811561633ecfd7c0d736398eedb82003`. Declared measure `-`, selector `skipped`, host `-`. Hosted diagnostics: scope `full`, tests `success`, fuzz `success`. Operator override: -.

- Snapshot admission [run 47726333830, attempt 1](https://github.com/buster14a/buster/actions/runs/47726333830/attempts/1): SHA `8abd0cf944f04d154dda1ec1ad7e4330fe7153db`, request `20261207.47709455350.10001.admit`; API `failure`. Declared coverage `full`, native `passed` (`run`), hardware `admit`, record outcome `failed`; inventory `a8815def33fd302e92b18ff8b88f89b1d83e83b0`, worker `5c5ef51e811561633ecfd7c0d736398eedb82003`. Declared measure `-`, selector `skipped`, host `9700X/6.18.50-2-lts/0xb404038/gcc-16.2.1/glibc_2.44/sw-5de23515e945f0a3`. Hosted diagnostics: scope `plain`, tests `skipped`, fuzz `skipped`. Operator override: -. Native [job 146331147355](https://github.com/buster14a/buster/actions/runs/47726333830/job/146331147355): `failure`; started 2026-12-07T01:18:33Z; finished 2026-12-07T01:55:13Z; coverage published 2026-12-07T01:55:39Z.

- Immutable ledger: [run 47709881597, attempt 1](https://github.com/buster14a/buster/actions/runs/47709881597/attempts/1), SHA `8abd0cf944f04d154dda1ec1ad7e4330fe7153db`, `deferred`, coverage `full`, hosted preparation.

- Immutable ledger: [run 47726333830, attempt 1](https://github.com/buster14a/buster/actions/runs/47726333830/attempts/1), SHA `8abd0cf944f04d154dda1ec1ad7e4330fe7153db`, `failed`, coverage `full`, admitted snapshot.

## 2026-12-08 — failed

failed. Reporting grace: elapsed. Hardware deadline: 2026-12-08T07:00:00Z; reporting deadline: 2026-12-08T09:00:00Z.

Original pin: `d33112448b4f83bd451a0db5b1c1ccf570276573`; [coordinator 47916255947](https://github.com/buster14a/buster/actions/runs/47916255947).

Retained admission history: 1 failed/blocked, 0 interrupted.

- Hosted preparation [run 47917877267, attempt 1](https://github.com/buster14a/buster/actions/runs/47917877267/attempts/1): SHA `d33112448b4f83bd451a0db5b1c1ccf570276573`, request `20261208.47916255947.1.defer`; API `success`. Declared coverage `full`, native `-` (`run`), hardware `skip`, record outcome `deferred`; inventory `4150676a347c7f6843561a76d4aad6e40350b557`, worker `5c5ef51e811561633ecfd7c0d736398eedb82003`. Declared measure `-`, selector `skipped`, host `-`. Hosted diagnostics: scope `full`, tests `success`, fuzz `success`. Operator override: -.

- Snapshot admission [run 47959482162, attempt 1](https://github.com/buster14a/buster/actions/runs/47959482162/attempts/1): SHA `d33112448b4f83bd451a0db5b1c1ccf570276573`, request `20261208.47916255947.10001.admit`; API `failure`. Declared coverage `full`, native `passed` (`run`), hardware `admit`, record outcome `failed`; inventory `4150676a347c7f6843561a76d4aad6e40350b557`, worker `5c5ef51e811561633ecfd7c0d736398eedb82003`. Declared measure `-`, selector `skipped`, host `9700X/6.18.50-2-lts/0xb404038/gcc-16.2.1/glibc_2.44/sw-5de23515e945f0a3`. Hosted diagnostics: scope `plain`, tests `skipped`, fuzz `skipped`. Operator override: -. Native [job 147126359484](https://github.com/buster14a/buster/actions/runs/47959482162/job/147126359484): `failure`; started 2026-12-08T01:22:16Z; finished 2026-12-08T01:57:05Z; coverage published 2026-12-08T01:57:37Z.

- Immutable ledger: [run 47917877267, attempt 1](https://github.com/buster14a/buster/actions/runs/47917877267/attempts/1), SHA `d33112448b4f83bd451a0db5b1c1ccf570276573`, `deferred`, coverage `full`, hosted preparation.

- Immutable ledger: [run 47959482162, attempt 1](https://github.com/buster14a/buster/actions/runs/47959482162/attempts/1), SHA `d33112448b4f83bd451a0db5b1c1ccf570276573`, `failed`, coverage `full`, admitted snapshot.

## 2026-12-09 — failed

failed. Reporting grace: elapsed. Hardware deadline: 2026-12-09T07:00:00Z; reporting deadline: 2026-12-09T09:00:00Z.

Original pin: `9174a3cd62f0368ae7f7592efb5df5a40584e2fa`; [coordinator 48144007282](https://github.com/buster14a/buster/actions/runs/48144007282).

Retained admission history: 1 failed/blocked, 0 interrupted.

- Hosted preparation [run 48160632995, attempt 1](https://github.com/buster14a/buster/actions/runs/48160632995/attempts/1): SHA `9174a3cd62f0368ae7f7592efb5df5a40584e2fa`, request `20261209.48144007282.1.defer`; API `failure`. Declared coverage `full`, native `-` (`run`), hardware `skip`, record outcome `blocked-hosted`; inventory `c6d4bc5f6e8cba9e41f15a18b27d3564d6881812`, worker `eda77f49df18a778f8257aafca17d7c91e9a8e0d`. Declared measure `-`, selector `skipped`, host `-`. Hosted diagnostics: scope `full`, tests `failure`, fuzz `success`. Operator override: -.

- Snapshot admission [run 48201605474, attempt 1](https://github.com/buster14a/buster/actions/runs/48201605474/attempts/1): SHA `9174a3cd62f0368ae7f7592efb5df5a40584e2fa`, request `20261209.48144007282.10001.admit`; API `failure`. Declared coverage `full`, native `passed` (`run`), hardware `admit`, record outcome `failed`; inventory `c6d4bc5f6e8cba9e41f15a18b27d3564d6881812`, worker `eda77f49df18a778f8257aafca17d7c91e9a8e0d`. Declared measure `-`, selector `skipped`, host `9700X/6.18.50-2-lts/0xb404038/gcc-16.2.1/glibc_2.44/sw-5de23515e945f0a3`. Hosted diagnostics: scope `plain`, tests `skipped`, fuzz `skipped`. Operator override: -. Native [job 147962489788](https://github.com/buster14a/buster/actions/runs/48201605474/job/147962489788): `failure`; started 2026-12-09T01:19:12Z; finished 2026-12-09T02:05:25Z; coverage published 2026-12-09T02:06:00Z.

- Immutable ledger: [run 48160632995, attempt 1](https://github.com/buster14a/buster/actions/runs/48160632995/attempts/1), SHA `9174a3cd62f0368ae7f7592efb5df5a40584e2fa`, `blocked-hosted`, coverage `full`, hosted preparation.

- Immutable ledger: [run 48201605474, attempt 1](https://github.com/buster14a/buster/actions/runs/48201605474/attempts/1), SHA `9174a3cd62f0368ae7f7592efb5df5a40584e2fa`, `failed`, coverage `full`, admitted snapshot.

## 2026-12-10 — failed

failed. Reporting grace: elapsed. Hardware deadline: 2026-12-10T07:00:00Z; reporting deadline: 2026-12-10T09:00:00Z.

Original pin: `45fb0a0ffc321fc42e3cb5819c19ff53138ef341`; [coordinator 48421439947](https://github.com/buster14a/buster/actions/runs/48421439947).

Retained admission history: 1 failed/blocked, 0 interrupted.

- Hosted preparation [run 48422218376, attempt 1](https://github.com/buster14a/buster/actions/runs/48422218376/attempts/1): SHA `45fb0a0ffc321fc42e3cb5819c19ff53138ef341`, request `20261210.48421439947.1.defer`; API `success`. Declared coverage `full`, native `-` (`run`), hardware `skip`, record outcome `deferred`; inventory `7e28f4bb20e8b43c6988974b580b0b7b3c90851c`, worker `b5a3ea0e6055816fcf3e4095a22f1b7531e2a2ee`. Declared measure `-`, selector `skipped`, host `-`. Hosted diagnostics: scope `full`, tests `success`, fuzz `success`. Operator override: -.

- Snapshot admission [run 48444930962, attempt 1](https://github.com/buster14a/buster/actions/runs/48444930962/attempts/1): SHA `45fb0a0ffc321fc42e3cb5819c19ff53138ef341`, request `20261210.48421439947.10001.admit`; API `failure`. Declared coverage `full`, native `-` (`run`), hardware `admit`, record outcome `failed`; inventory `7e28f4bb20e8b43c6988974b580b0b7b3c90851c`, worker `b5a3ea0e6055816fcf3e4095a22f1b7531e2a2ee`. Declared measure `-`, selector `skipped`, host `9700X/6.18.50-2-lts/0xb404038/gcc-16.2.1/glibc_2.44/sw-5de23515e945f0a3`. Hosted diagnostics: scope `plain`, tests `skipped`, fuzz `skipped`. Operator override: -. Native [job 148813760077](https://github.com/buster14a/buster/actions/runs/48444930962/job/148813760077): `failure`; started 2026-12-10T01:17:49Z; finished 2026-12-10T01:18:40Z; coverage published 2026-12-10T01:19:05Z.

- Immutable ledger: [run 48422218376, attempt 1](https://github.com/buster14a/buster/actions/runs/48422218376/attempts/1), SHA `45fb0a0ffc321fc42e3cb5819c19ff53138ef341`, `deferred`, coverage `full`, hosted preparation.

- Immutable ledger: [run 48444930962, attempt 1](https://github.com/buster14a/buster/actions/runs/48444930962/attempts/1), SHA `45fb0a0ffc321fc42e3cb5819c19ff53138ef341`, `failed`, coverage `full`, admitted snapshot.

## 2026-12-11 — complete-at-pin

on-time full native measurement. Reporting grace: elapsed. Hardware deadline: 2026-12-11T07:00:00Z; reporting deadline: 2026-12-11T09:00:00Z.

Original pin: `0a49a1bff23c249afaa5a34613f79bbb43eb50ab`; [coordinator 48635266564](https://github.com/buster14a/buster/actions/runs/48635266564).

Retained admission history: 0 failed/blocked, 0 interrupted.

- Hosted preparation [run 48646853116, attempt 1](https://github.com/buster14a/buster/actions/runs/48646853116/attempts/1): SHA `0a49a1bff23c249afaa5a34613f79bbb43eb50ab`, request `20261211.48635266564.1.defer`; API `success`. Declared coverage `full`, native `-` (`run`), hardware `skip`, record outcome `deferred`; inventory `1a315f9e6a93046ed30ad70efedb0bcd78a8106b`, worker `b5a3ea0e6055816fcf3e4095a22f1b7531e2a2ee`. Declared measure `-`, selector `skipped`, host `-`. Hosted diagnostics: scope `full`, tests `success`, fuzz `success`. Operator override: -.

- Snapshot admission [run 48686960799, attempt 1](https://github.com/buster14a/buster/actions/runs/48686960799/attempts/1): SHA `0a49a1bff23c249afaa5a34613f79bbb43eb50ab`, request `20261211.48635266564.10001.admit`; API `success`. Declared coverage `full`, native `passed` (`run`), hardware `admit`, record outcome `complete`; inventory `1a315f9e6a93046ed30ad70efedb0bcd78a8106b`, worker `b5a3ea0e6055816fcf3e4095a22f1b7531e2a2ee`. Declared measure `-`, selector `skipped`, host `9700X/6.18.50-2-lts/0xb404038/gcc-16.2.1/glibc_2.44/sw-5de23515e945f0a3`. Hosted diagnostics: scope `plain`, tests `skipped`, fuzz `skipped`. Operator override: -. Native [job 149660845816](https://github.com/buster14a/buster/actions/runs/48686960799/job/149660845816): `success`; started 2026-12-11T01:21:39Z; finished 2026-12-11T01:59:20Z; coverage published 2026-12-11T02:00:04Z.

- Immutable ledger: [run 48646853116, attempt 1](https://github.com/buster14a/buster/actions/runs/48646853116/attempts/1), SHA `0a49a1bff23c249afaa5a34613f79bbb43eb50ab`, `deferred`, coverage `full`, hosted preparation.

- Immutable ledger: [run 48686960799, attempt 1](https://github.com/buster14a/buster/actions/runs/48686960799/attempts/1), SHA `0a49a1bff23c249afaa5a34613f79bbb43eb50ab`, `complete`, coverage `full`, admitted snapshot.

## Observation result

35 closed cycles: 10 complete, 25 known incomplete, 0 awaiting evidence. **incomplete**.

This observation does not change the ledger, retry work, waive failures or certify hosted preparation. Retain this receipt and its inputs when documenting a recovery.
