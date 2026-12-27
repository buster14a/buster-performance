// Smoke-test kernel for NVIDIA GPUs, in C through clang's nvptx64 target. Not a part of the #6439 benchmark.
// For each 64 input bytes it writes one mask with a bit for every newline. The host build of the same source
// (without __NVPTX__) is the reference.
typedef unsigned char u8;
typedef unsigned int u32;
typedef unsigned long long u64;

static inline u64 newline_mask(const u8 *bytes)
{
    u64 mask = 0;
    for (u32 i = 0; i < 64; i += 1)
    {
        mask |= (u64)(bytes[i] == '\n') << i;
    }
    return mask;
}

#ifdef __NVPTX__
__attribute__((nvptx_kernel)) void newline_masks(const u8 *input, u64 *output, u32 block_count)
{
    u32 group = __nvvm_read_ptx_sreg_ctaid_x();
    u32 group_size = __nvvm_read_ptx_sreg_ntid_x();
    u32 block = group * group_size + __nvvm_read_ptx_sreg_tid_x();
    if (block < block_count)
    {
        output[block] = newline_mask(input + (u64)block * 64);
    }
}
#endif
