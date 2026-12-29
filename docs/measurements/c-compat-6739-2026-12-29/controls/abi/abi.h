// Shared SysV AMD64 LP64 ABI fixture (#6739). Only the selected BUSTER_CASE's
// declarations are visible, so a missing feature in one case leaves the rest.

#ifndef BUSTER_ABI_H
#define BUSTER_ABI_H

#if BUSTER_CASE == 1
long abi_ints(long a0, long a1, long a2, long a3, long a4, long a5, long a6, long a7);
double abi_doubles(double d0, double d1, double d2, double d3, double d4,
                   double d5, double d6, double d7, double d8, double d9);
#endif

#if BUSTER_CASE == 2
typedef struct AbiMix AbiMix;
struct AbiMix
{
    int i;
    int j;
    double d;
};
AbiMix abi_mix(int tag, AbiMix m, double scale, int tail);
#endif

#if BUSTER_CASE == 3
typedef struct AbiBig AbiBig;
struct AbiBig
{
    long a;
    long b;
    long c;
};
AbiBig abi_big(long tag, AbiBig x, long tail);
#endif

#if BUSTER_CASE == 4
int abi_subword_args(signed char sc, unsigned char uc, short ss, unsigned short us, int base);
signed char abi_ret_sc(int x);
unsigned char abi_ret_uc(int x);
short abi_ret_ss(int x);
unsigned short abi_ret_us(int x);
#endif

#if BUSTER_CASE == 5
long abi_decay(int a[], int n, int m[][3], int* p, const int* q);
#endif

#if BUSTER_CASE == 6
long abi_var(int n, ...);
#endif

#endif
