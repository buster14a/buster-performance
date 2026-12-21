// One-off census sink (record simd-payoff-model-2026-12-21): one byte per event per stream, in a shared file mapping
// (the driver leaves through _exit, so nothing is flushed at exit). The first 8 bytes of each file hold the count.
#include <fcntl.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/mman.h>
#include <unistd.h>
#define WF_RUNS_STREAMS 4
#define WF_RUNS_CAP (64u << 20)
static uint8_t* wf_runs_buf[WF_RUNS_STREAMS];
void wf_runs_put(int stream, unsigned value)
{
    if (wf_runs_buf[stream] == NULL)
    {
        const char* prefix = getenv("WF_RUNS_PREFIX");
        char path[512];
        snprintf(path, sizeof(path), "%s.%d.bin", prefix != NULL ? prefix : "/dev/shm/wf_runs", stream);
        int fd = open(path, O_RDWR | O_CREAT | O_TRUNC, 0644);
        if (fd < 0 || ftruncate(fd, WF_RUNS_CAP) != 0)
        {
            abort();
        }
        wf_runs_buf[stream] = mmap(NULL, WF_RUNS_CAP, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
        if (wf_runs_buf[stream] == MAP_FAILED)
        {
            abort();
        }
    }
    uint64_t* count = (uint64_t*)wf_runs_buf[stream];
    if (*count + 8u < WF_RUNS_CAP)
    {
        wf_runs_buf[stream][8u + *count] = (uint8_t)(value > 255u ? 255u : value);
        *count += 1u;
    }
}
