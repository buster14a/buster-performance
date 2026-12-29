#!/bin/bash
# zstdfix.sh: zstd with common/cpu.h's cpuid statements taken out (its three forms of asm are refused), so that all 32 units compile.
R=$(cd "$(dirname "$0")" && pwd); cd $R; ulimit -c 0; mkdir -p in/zstdp && cp -r in/zstd-1.5.6/lib in/zstdp/ && sed -i 's/^#elif defined(__x86_64__) || defined(_M_X64) || defined(__i386__)$/#elif 0/' in/zstdp/lib/common/cpu.h && grep -c '^#elif 0' in/zstdp/lib/common/cpu.h
PROJ="zstdp" ARMS="cc opt" RES=results4.txt ./accept.sh
