# Old-style declarator boundaries after #6789

[Buster #6569](https://github.com/buster14a/buster/pull/6569) has reviewed source head `c00a15b25ab69157dcd9db887f65b049a477a4b5`. The [clean trial merge](https://github.com/buster14a/buster/commit/ac86a5d097471474ba7fbbcf6f5e9861525f5bde) with main `2b43a623bb14fc6b0488c6b25960444bfe9bf47a` has tree `5e5b02a00198753415becfda52e4b8e4c393ef1a`. This trial includes #7000 and #6789.

## Optimizer and runtime objects

The [optimizer report](opt-1a81d86cb708d752/report.md) covers the default profile, 16 cells on a Ryzen 7 9700X. The slowest ratio was 1.0026. All [74 runtime object pairs](runtime/same-objects.txt) matched, including both modes of the SQLite, Lua, speedtest1 and radbin inputs. The [p0 compiler hashes](runtime/sha256.txt) match the manifest.

Use Clang 23.1.4 with the pinned inputs and the same benchmark tool. Use the project runtime object comparison with the p0 pair.

```sh
export BUSTER_SWEEP_BASE=2b43a623bb14fc6b0488c6b25960444bfe9bf47a
BUSTER_SWEEP_DRIVER=buster-opt build/wf_bench --sweep build build/join-6569-opt "$INPUTS" ac86a5d09
s=build/join-6569-opt
bash samerun.sh "$s/base/p0/buster-cc" "$s/head/p0/buster-cc" "$INPUTS" "$SPEEDTEST1"
```

## C and C++ drivers

All 16 cells in the [C default profile](cc-c910d9f0681f7ed1/report.md) passed, with a slowest ratio of 1.0050. All eight [C++ header measurements](cxx-04b6c9d3a961f87c/report.md) passed, with a slowest ratio of 1.0020. The comparison uses Clang 23.1.4 throughout. For this base, the C++ placements passed the original layout checks with the same compiler as the other two programs. The earlier Clang 22 build applies only to the prior record.

```sh
export BUSTER_SWEEP_BASE=2b43a623bb14fc6b0488c6b25960444bfe9bf47a
BUSTER_SWEEP_DRIVER=buster-cc build/wf_bench --sweep build build/join-6569-cc "$INPUTS" ac86a5d09
BUSTER_SWEEP_DRIVER=buster-cxx build/wf_bench --sweep build build/join-6569-cxx "$INPUTS" ac86a5d09
```
