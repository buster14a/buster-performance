// Runs kernel.c's newline_masks on GPU 0 through the CUDA driver API and compares every result with the CPU's.
// It loads libcuda.so.1 at run time, so building it needs no CUDA SDK:
//     cc -O2 -o smoke smoke.c -ldl && ./smoke kernel.ptx [MIB]
// Exit status: 0 all results equal, 1 anything else. The copy rates are a sanity check, not a benchmark.
#include <dlfcn.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "kernel.c"

typedef uint64_t DevicePointer;

static void check(int result, const char *what)
{
    if (result != 0)
    {
        fprintf(stderr, "FAIL %s: CUDA error %d\n", what, result);
        exit(1);
    }
}

static void *symbol(void *library, const char *name)
{
    void *result = dlsym(library, name);
    if (!result)
    {
        fprintf(stderr, "FAIL libcuda has no %s\n", name);
        exit(1);
    }
    return result;
}

static double seconds(void)
{
    struct timespec now;
    clock_gettime(CLOCK_MONOTONIC, &now);
    return (double)now.tv_sec + (double)now.tv_nsec * 1e-9;
}

int main(int argc, char **argv)
{
    long mib = argc > 2 ? strtol(argv[2], 0, 10) : 100;
    if (argc < 2 || mib < 1 || mib > 1024)
    {
        fprintf(stderr, "usage: smoke KERNEL.ptx [MIB, 1 to 1024]\n");
        return 1;
    }

    void *cuda = dlopen("libcuda.so.1", RTLD_NOW);
    if (!cuda)
    {
        fprintf(stderr, "FAIL no libcuda.so.1: this machine has no NVIDIA driver\n");
        return 1;
    }
    int (*init)(unsigned) = symbol(cuda, "cuInit");
    int (*driver_version)(int *) = symbol(cuda, "cuDriverGetVersion");
    int (*device_get)(int *, int) = symbol(cuda, "cuDeviceGet");
    int (*device_name)(char *, int, int) = symbol(cuda, "cuDeviceGetName");
    int (*device_memory)(size_t *, int) = symbol(cuda, "cuDeviceTotalMem_v2");
    int (*context_create)(void **, unsigned, int) = symbol(cuda, "cuCtxCreate_v2");
    int (*context_synchronize)(void) = symbol(cuda, "cuCtxSynchronize");
    int (*module_load)(void **, const char *) = symbol(cuda, "cuModuleLoad");
    int (*module_function)(void **, void *, const char *) = symbol(cuda, "cuModuleGetFunction");
    int (*memory_allocate)(DevicePointer *, size_t) = symbol(cuda, "cuMemAlloc_v2");
    int (*host_allocate)(void **, size_t) = symbol(cuda, "cuMemAllocHost_v2");
    int (*copy_to_device)(DevicePointer, const void *, size_t) = symbol(cuda, "cuMemcpyHtoD_v2");
    int (*copy_to_host)(void *, DevicePointer, size_t) = symbol(cuda, "cuMemcpyDtoH_v2");
    int (*launch)(void *, unsigned, unsigned, unsigned, unsigned, unsigned, unsigned, unsigned, void *, void **, void **) =
        symbol(cuda, "cuLaunchKernel");

    int version = 0;
    int device = 0;
    char name[256] = {0};
    size_t total = 0;
    void *context = 0;
    void *module = 0;
    void *function = 0;
    check(init(0), "cuInit");
    check(driver_version(&version), "cuDriverGetVersion");
    check(device_get(&device, 0), "cuDeviceGet");
    check(device_name(name, (int)sizeof(name) - 1, device), "cuDeviceGetName");
    check(device_memory(&total, device), "cuDeviceTotalMem");
    printf("device: %s, %.1f GiB, driver supports CUDA %d.%d\n", name, (double)total / (1 << 30), version / 1000,
           version % 1000 / 10);
    check(context_create(&context, 0, device), "cuCtxCreate");
    double start = seconds();
    check(module_load(&module, argv[1]), "cuModuleLoad (the driver compiles the PTX here)");
    check(module_function(&function, module, "newline_masks"), "cuModuleGetFunction");
    printf("PTX load and compile: %.1f ms\n", (seconds() - start) * 1e3);

    size_t size = (size_t)mib << 20;
    uint32_t block_count = (uint32_t)(size / 64);
    size_t output_size = (size_t)block_count * sizeof(u64);
    u8 *input = 0;
    u8 *returned = 0;
    u64 *output = 0;
    DevicePointer device_input = 0;
    DevicePointer device_output = 0;
    check(host_allocate((void **)&input, size), "cuMemAllocHost input");
    check(host_allocate((void **)&returned, size), "cuMemAllocHost returned");
    check(host_allocate((void **)&output, output_size), "cuMemAllocHost output");
    check(memory_allocate(&device_input, size), "cuMemAlloc input");
    check(memory_allocate(&device_output, output_size), "cuMemAlloc output");
    uint32_t random = 0x6439;
    for (size_t i = 0; i < size; i += 1)
    {
        random ^= random << 13;
        random ^= random >> 17;
        random ^= random << 5;
        input[i] = (random & 31) == 0 ? '\n' : (u8)(random >> 24);
    }
    memset(returned, 0xa5, size);
    memset(output, 0xa5, output_size);

    start = seconds();
    check(copy_to_device(device_input, input, size), "copy to the device");
    double to_device = seconds() - start;

    void *arguments[] = {&device_input, &device_output, &block_count};
    start = seconds();
    check(launch(function, (block_count + 255) / 256, 1, 1, 256, 1, 1, 0, 0, arguments, 0), "cuLaunchKernel");
    check(context_synchronize(), "cuCtxSynchronize");
    double run = seconds() - start;

    start = seconds();
    check(copy_to_host(returned, device_input, size), "copy to the host");
    double to_host = seconds() - start;
    check(copy_to_host(output, device_output, output_size), "copy of the results");

    size_t wrong = 0;
    size_t newlines = 0;
    for (uint32_t block = 0; block < block_count; block += 1)
    {
        u64 expected = newline_mask(input + (size_t)block * 64);
        wrong += output[block] != expected;
        newlines += (size_t)__builtin_popcountll(expected);
    }
    int round_trip = memcmp(input, returned, size) == 0;
    printf("host to device: %ld MiB, %.2f GB/s\n", mib, (double)size / to_device * 1e-9);
    printf("kernel: %.3f ms\n", run * 1e3);
    printf("device to host: %ld MiB, %.2f GB/s\n", mib, (double)size / to_host * 1e-9);
    printf("round trip: %s\n", round_trip ? "equal" : "DIFFERENT");
    printf("masks: %zu of %u wrong, %zu newlines\n", wrong, block_count, newlines);
    int passed = round_trip && wrong == 0 && newlines > 0;
    printf("%s\n", passed ? "PASS" : "FAIL");
    return passed ? 0 : 1;
}
