# buster#7193 verification evidence (Wavefront Opt shared predefine key)

Correctness, byte-identity, runtime same-objects, and fault-injection evidence only — **no 9700X timing runs** (timing awaits independent review clearance).

- **Issue:** [buster14a/buster#7193](https://github.com/buster14a/buster/issues/7193) (part of #7187)
- **Branch:** `neon/astra-7187-7193`
- **Base commit (`origin/main`):** `121f20e2cd45f65504e7a6a24e8e15cac48b23d1` (tree `ea6109374d5db50ff94a8a8a7c79ac022ff44b61`)
- **Round-1 fault-checked commit:** `46a5ed2c1921b5810147037794c3c9849ffa1c5b` (tree `f34e6ebe09379b610ea50e4d5d817d32403371c4`)
- **Final verified head commit:** `64ff3394637f38814f6ad7a18ee6d80ab7047ebf` (tree `2543e4c121740ade0c72c4537564bb7aaea90612`)
- **Toolchain:** Pinned upstream Clang `23.1.4` (`7a941dfb2877a0b8cf30323fefa85ad019e0b0f5`, SHA-256 `c336d48383874cffaab0dc4c5c359456d871f21380b746520dde5c7f4c125a67`); `calls` gate verified with isolated `gcc (GCC) 16.2.1 20260810` (`known.tsv` unchanged) after reproducing the 6 `unnamed-wide-union` differences on unmodified base `121f20e2cd` under host `gcc (GCC) 16.2.1 20261122`.
- **Host:** Linux/x86-64 development host (no timing; private local paths replaced with placeholders).

## Files

- `byte-identity/wf_cc_md5_proof.txt`, `byte-identity/wf_cc_elf_diff.txt`: exact `md5sum` before/after comparison for `src/buster/compiler/{engine.h,unit.c,pp.c}` matched byte-for-byte against `llvm-dwarfdump --debug-line` on `wf_cc.o` (5,235/5,236 ELF sections identical; only section `#5231 .debug_line` differs by the 48 DWARF-5 file-MD5 checksum bytes; accepted by maintainer with zero code change in `buster-cc`).
- `byte-identity/matrix-23.1.4.txt`: Release build SHA-256, byte sizes, `cmp` statuses, and `cc_glibc.allow` check (`unexpected_undef_count=0`) for `buster-cc`, `buster-cxx`, `wf_cxx.o`, `wf_cc_strip.o`, `wf_cc_g0.o` (all `cmp=0`), raw `wf_cc.o` (48-byte DWARF-5 MD5 diff), and `wf_opt.o`/`buster-opt` (`cmp=1`).
- `byte-identity/same-unaffected-23.1.4.log`, `byte-identity/same-opt-23.1.4.log`: `same-code revisions --strict --file` proving all four unaffected shipped programs (`buster-cc`, `buster-cxx`, `buster-ld`, `buster-ldc`) are byte-for-byte identical, and `same-code revisions` showing only `wf_predef_cfg_hash_cold`, `wf_pp_seed_cli_predefs_cold`, and `wf_opt_seed_predefs_cold` changed in `buster-opt` (3 of 6,417 pieces).
- `runtime-proof/samerun.log`, `runtime-proof/samerun.sh`: runtime same-objects proof comparing base vs head `buster-opt` (`-O2` and `-O2 --wf-opt`) across `speedtest1`, `radbin`, and `Lua` (`74 same, 0 different`, all exits `0 0`).
- `gates/wf_gates-final.log`: full `wf_gates` run on `64ff3394637f38814f6ad7a18ee6d80ab7047ebf` with Clang `23.1.4`, isolated GCC `16.2.1 20260810`, and `--parent-cc`/`--parent-opt` (`16/16` gates ALL PASS, including `objcheck` `1,926` `-O0` + `1,926` `-O2` objects byte-identical vs `121f20e2cd`, `opt`, `san`, `cxx`, `calls`).
- `gates/calls-base-121f20e2cd-gcc16.2.1-20261122.log`, `gates/calls-base-121f20e2cd-gcc16.2.1-20260810.log`, `gates/wf_gates-46a5ed2c19-gcc16.2.1-20261122.log`: reproduction of `v3:150` and `v4:53,76,113,219,346` on unmodified base `121f20e2cd` under host GCC `16.2.1 20261122` vs clean 0-unexpected pass under isolated GCC `16.2.1 20260810`.
- `tests/opt1-{release,san}-N28.log`: standalone Release (`2.064s`) and ASan+UBSan+LSan (`20.979s`) `wf_opt_test --opt1` logs on `64ff3394637f38814f6ad7a18ee6d80ab7047ebf` (`N=28` configs, `756` ordered pairs/variant across `direct`, `header`, `direct+fail` (`756/756`), `header+fail` (`756/756`), `64` reset-before-mutate transitions, `-fpic`/`-fpie` level-2 aliasing verified).
- `tests/repro-{base,final}-{direct,header}.txt`: issue `#7193` 14-setting reproduction (`182` pairs: `26` bad -> `0` bad in both direct and header modes).
- `faults/`: disposable-copy mutation diffs, compile/test commands, exit codes, raw outputs, and restoration proofs for all 8 `wf_opt_predef_key` omissions (`key_omit_*.log`), all 8 `wf_predef_cfg_hash_cold` omissions (`hash_omit_*.log`), Fault A (`fault_A_pie_in_pic_bit.log`: `pie` bit shifted by 19 onto `pic` bit), and Fault B (`fault_B_disable_prepare_recheck.log`: `wf_prepare_unit_cold` post-reset recheck disabled), all `compile_exit=0`, `test_exit=1`, `restore_test_exit=0`.
- `checks/`: `queue-facts-changed.log`, `all-policy.log` (`style`, `single_return`, `inventory`, `guide-size`, `modules --area base`, `git diff --check`, `queue-conflicts --local`, `dco audit`), `ci-self-tests.log`, and `dco-status.log`.
