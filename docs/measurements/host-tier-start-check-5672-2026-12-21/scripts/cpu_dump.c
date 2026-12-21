// Prints what src/buster/compiler/host_tier.h's host_cpu_read reads, as a HostCpu initializer's values.
#include <stdio.h>
#include <buster/compiler/host_tier.h>
int main(void)
{
    const HostCpu cpu = host_cpu_read();
    printf("leaf1_ecx=0x%08x leaf7_ebx=0x%08x leaf7_ecx=0x%08x extended1_ecx=0x%08x xcr0=0x%llx tier=%d\n", cpu.leaf1_ecx, cpu.leaf7_ebx, cpu.leaf7_ecx, cpu.extended1_ecx,
           (unsigned long long)cpu.xcr0, (int)host_tier_select(&cpu));
    printf("oracle: v4=%d v3=%d aes=%d vbmi=%d vbmi2=%d vpopcntdq=%d bitalg=%d vnni=%d gfni=%d vaes=%d\n", __builtin_cpu_supports("x86-64-v4") != 0,
           __builtin_cpu_supports("x86-64-v3") != 0, __builtin_cpu_supports("aes") != 0, __builtin_cpu_supports("avx512vbmi") != 0, __builtin_cpu_supports("avx512vbmi2") != 0,
           __builtin_cpu_supports("avx512vpopcntdq") != 0, __builtin_cpu_supports("avx512bitalg") != 0, __builtin_cpu_supports("avx512vnni") != 0,
           __builtin_cpu_supports("gfni") != 0, __builtin_cpu_supports("vaes") != 0);
    return 0;
}
