  tokens replay their cases: PASS
  rows left out, repeated or unexpected are no results: PASS
wf_calls base: FAIL: a compiler took part in fewer than half of the cases
wf_calls base: 10 signatures, 44 pairings run, 0 wrong; the cases that ran, as caller and callee: clang 10 10 gcc 10 10 cc 0 2
wf_calls base: 0 right, 0 as listed, 10 unexpected; clang and gcc differ on 0; 0 refusals listed
  everything: 8 of 10 cases show it, 0 pairings that it can't touch are wrong: PASS
wf_calls base: FAIL: a compiler took part in fewer than half of the cases
wf_calls base: 10 signatures, 44 pairings run, 0 wrong; the cases that ran, as caller and callee: clang 10 10 gcc 10 10 cc 0 2
wf_calls base: 0 right, 10 as listed, 0 unexpected; clang and gcc differ on 0; 0 refusals listed
  everything, with its failures listed: PASS
wf_calls base: 50 signatures, 450 pairings run, 73 wrong; the cases that ran, as caller and callee: clang 50 50 gcc 50 50 cc 50 50
wf_calls base: 26 right, 0 as listed, 24 unexpected; clang and gcc differ on 1; 0 refusals listed
  callee's result: 23 of 50 cases show it, 0 pairings that it can't touch are wrong: PASS
wf_calls base: 50 signatures, 450 pairings run, 121 wrong; the cases that ran, as caller and callee: clang 50 50 gcc 50 50 cc 50 50
wf_calls base: 10 right, 0 as listed, 40 unexpected; clang and gcc differ on 1; 0 refusals listed
  caller's crash: 39 of 50 cases show it, 0 pairings that it can't touch are wrong: PASS
wf_calls base: 50 signatures, 375 pairings run, 4 wrong; the cases that ran, as caller and callee: clang 50 50 gcc 50 50 cc 35 35
wf_calls base: 34 right, 0 as listed, 16 unexpected; clang and gcc differ on 1; 0 refusals listed
  refusal: 15 of 50 cases show it, 0 pairings that it can't touch are wrong: PASS
wf_calls base: 100 signatures, 900 pairings run, 4 wrong; the cases that ran, as caller and callee: clang 100 100 gcc 100 100 cc 100 100
wf_calls base: 99 right, 0 as listed, 1 unexpected; clang and gcc differ on 1; 0 refusals listed
  sound: 0 of 100 cases show it, 0 pairings that it can't touch are wrong: PASS
wf_calls base: 50 signatures, 375 pairings run, 4 wrong; the cases that ran, as caller and callee: clang 50 50 gcc 50 50 cc 35 35
wf_calls base: 34 right, 16 as listed, 0 unexpected; clang and gcc differ on 1; 0 refusals listed
wf_calls base: 100 signatures, 900 pairings run, 4 wrong; the cases that ran, as caller and callee: clang 100 100 gcc 100 100 cc 100 100
wf_calls base: 99 right, 1 as listed, 0 unexpected; clang and gcc differ on 1; 0 refusals listed
wf_calls base: 200 signatures, 1800 pairings run, 21 wrong; the cases that ran, as caller and callee: clang 200 200 gcc 200 200 cc 200 200
wf_calls base: 185 right, 0 as listed, 15 unexpected; clang and gcc differ on 2; 0 refusals listed
  narrow arguments: 13 of 200 cases show it, 0 pairings that it can't touch are wrong: PASS
wf_calls base: 50 signatures, 383 pairings run, 134 wrong; the cases that ran, as caller and callee: clang 50 50 gcc 50 50 cc 38 38
wf_calls base: 5 right, 0 as listed, 45 unexpected; clang and gcc differ on 1; 0 refusals listed
  shared convention: 26 of 50 cases show it, 0 pairings that it can't touch are wrong: PASS
base case 1 is listed as clang>cc (#1) and is right: update /tmp/wf_calls.TMP/fault5/known.tsv
wf_calls base: 50 signatures, 375 pairings run, 4 wrong; the cases that ran, as caller and callee: clang 50 50 gcc 50 50 cc 35 35
wf_calls base: 34 right, 16 as listed, 1 unexpected; clang and gcc differ on 1; 0 refusals listed
base case 1 is listed as clang>cc (#1) and is right: update /tmp/wf_calls.TMP/fault0/known.tsv
wf_calls base: 100 signatures, 900 pairings run, 4 wrong; the cases that ran, as caller and callee: clang 100 100 gcc 100 100 cc 100 100
wf_calls base: 99 right, 1 as listed, 1 unexpected; clang and gcc differ on 1; 0 refusals listed
  sound, with its failures listed: PASS
base case 4 is listed as clang>cc (#1) and is cc>-,->cc: update /tmp/wf_calls.TMP/fault5/known.tsv
wf_calls base: 50 signatures, 375 pairings run, 4 wrong; the cases that ran, as caller and callee: clang 50 50 gcc 50 50 cc 35 35
wf_calls base: 34 right, 15 as listed, 1 unexpected; clang and gcc differ on 1; 0 refusals listed
  refusal, with its failures listed: PASS
wf_calls base: 50 signatures, 383 pairings run, 134 wrong; the cases that ran, as caller and callee: clang 50 50 gcc 50 50 cc 38 38
wf_calls base: 5 right, 45 as listed, 0 unexpected; clang and gcc differ on 1; 0 refusals listed
base case 1 is listed as clang>cc (#1) and is right: update /tmp/wf_calls.TMP/fault1/known.tsv
wf_calls base: 50 signatures, 383 pairings run, 134 wrong; the cases that ran, as caller and callee: clang 50 50 gcc 50 50 cc 38 38
wf_calls base: 5 right, 45 as listed, 1 unexpected; clang and gcc differ on 1; 0 refusals listed
base case 2 is listed as clang>cc (#1) and is clang>cc,gcc>cc,cc>clang,cc>gcc: update /tmp/wf_calls.TMP/fault1/known.tsv
wf_calls base: 50 signatures, 383 pairings run, 134 wrong; the cases that ran, as caller and callee: clang 50 50 gcc 50 50 cc 38 38
wf_calls base: 5 right, 44 as listed, 1 unexpected; clang and gcc differ on 1; 0 refusals listed
  shared convention, with its failures listed: PASS
wf_calls self-test: PASS
