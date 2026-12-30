# Checked arithmetic comparison for Buster #6522

I compared both drivers at [51ad0a441](https://github.com/buster14a/buster/commit/51ad0a441fd5bf665e214ab7faebbec9c7dfd71c) with Clang 23.1.4 on x86-64 Linux. Each result records the overflow flag and both 64-bit halves of the stored integer converted to unsigned 128 bits. All three binaries produced identical output.

The corpus covers 888 signatures for addition, subtraction and multiplication. It combines signed and unsigned 8-, 32-, 64- and 128-bit operands and destinations with at least one 128-bit type. Each signature uses the Cartesian product of 72 edge inputs and another 1,024 deterministic pseudorandom pairs. The corpus contains 5,512,704 comparisons per driver. The inputs intentionally include repeated boundary values.

To reproduce, unpack the directory and run the following command inside it, with Clang 23.1.4 on the path. Allow about 410 MB of scratch space.

```sh
CC_UNDER_TEST=/path/to/buster-cc OPT_UNDER_TEST=/path/to/buster-opt bash compare.sh
```

This checks generated arithmetic results. The atomic retry fixtures and independent source review are separate.
