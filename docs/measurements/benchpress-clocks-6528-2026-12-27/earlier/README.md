# Which seconds were already stale?

I counted work after a submitter's time of supersession, keeping any part of an in-progress indivisible cell separate. A later commit alone does not give that time. The distinction matters in both directions.

### Before the live observation

[The nine retained logs](survivors.tsv) had birth times from the later merge of #6512 and #6515 and last writes before the live observation. I used whole-second file birth and modification timestamps as a screen and summed the logged held times. Other directories had already been removed, so this is a survivor sample. It cannot give an arrival rate, an exact lock wait or an estimate of all work that became stale. The records total 6,440.43 inner seconds. Seven already appear in the archive cohort, so never add the cohorts.

Three earlier comparisons took **2,450.62 s** on revisions later followed by other timed revisions in the same PR. All three stopped writing before the later revision's recorded committer time, by at least 116 s. Zero of those seconds are shown to be stale by those replacements. A committer clock is only a cross-check. It cannot say when the submitter decided to change course.

| PR | Earlier manifest | Held s | Last log write, UTC | Later timed head | Commit time, UTC |
| --- | --- | ---: | --- | --- | --- |
| [6531](https://github.com/buster14a/buster/pull/6531#issuecomment-8103298574) | `50e0f40b464fffb9` | 793.41 | Dec 26 21:03:44 | [a96b69af5](https://github.com/buster14a/buster/compare/1d9555d616663932b92af2544d2ceb1e0c1d0ed4...a96b69af53d510c37d8d48227c1811cbbaf99520) | Dec 26 21:30:17 |
| [6539](https://github.com/buster14a/buster/pull/6539#issuecomment-8105825213) | `f568c630c5729a60` | 783.87 | Dec 26 22:58:07 | [8347a33c3](https://github.com/buster14a/buster/compare/1e8cc6386b975b85728e8bf262dfd78e1982faee...8347a33c338bb8c4175055fc5f51eacc093f9fd4) | Dec 27 09:14:20 |
| [6539](https://github.com/buster14a/buster/pull/6539#issuecomment-8118162879) | `26b0a456e832b7d4` | 873.34 | Dec 27 10:12:24 | [6f836b4da](https://github.com/buster14a/buster/compare/8347a33c338bb8c4175055fc5f51eacc093f9fd4...6f836b4da0ca6937b25426b3c00f904a9bf1b896) | Dec 27 10:14:20 |

The [24-cell partial](610018f138523688/base.tsv) consumed 349.33 s in four holds. Both readers return 3. Its log stopped at 16:28:34 UTC. [The checked head](https://github.com/buster14a/buster/actions/runs/52134119094) was still the head of [#6525](https://github.com/buster14a/buster/pull/6525) at 18:07 UTC. There is no reason code. Partial cost is observable, the cause is unknown.

[Another retained run](620369a672401f8b/base.tsv) has no established public PR association here. All 74 cells, including ten full retests, were readable. Both readers return 1. Replay matches all [14 turns](retained.tsv). Its over-limit result is useful evidence and no reason to infer supersession.

### During the live observation

A real false-positive example was [#6559](https://github.com/buster14a/buster/pull/6559#issuecomment-8126719394). Manifest `f56e4ac69a7a540e` was queued against `a458bc71e` before the PR was opened. By 17:53 UTC the public head was `5a032a78c`. [The intervening changes](https://github.com/buster14a/buster/compare/a458bc71ef148634e1543ca4f7bfef6e2a61b96c...5a032a78ce6eda714eb8416e9ec6ebf12dc5e1b5) affected tests, guides and the module inventory. The author explicitly said that the pending compiler was unchanged. This check is evidence of intent at that time. Only the exact receipt reader can attest a manifest. Nothing here carries its result to a different revision.

### Positive controls

The [changed-while-waiting fixture](../fixtures/changed/turns.tsv) puts the marker seven seconds into a twenty-second wait. Subsequent inner work is 498.6544 s. The [in-flight fixture](../fixtures/inside/turns.tsv) marks a 121 s cell two seconds in, leaving 119 s indivisible and 377.6544 s in later cells. The code only observes. Both runs keep their original receipts. Neither contributes to real savings or throughput.
