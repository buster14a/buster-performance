#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>
#include <time.h>
#include <unistd.h>
typedef struct String8 { char* pointer; uint64_t length; } String8;
#define BUSTER_ARRAY_LENGTH(x) (sizeof(x) / sizeof((x)[0]))
#include "buster/compiler/x86_64_encoder.c"
#include "buster/compiler/lane.c"
#include "buster/compiler/link.c"
#include "buster/compiler/link_program.c"
typedef struct Sample {
    Link* link;
    uint64_t times[31];
} Sample;
static uint64_t now(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC_RAW, &ts);
    return ts.tv_sec * UINT64_C(1000000000) + ts.tv_nsec;
}
static void check_sample(void* argument)
{
    Sample* sample = argument;
    uint32_t worker = lane_index();
    for (uint32_t iteration = 0; iteration <= BUSTER_ARRAY_LENGTH(sample->times); ++iteration) {
        lane_sync();
        uint64_t start = worker == 0 ? now() : 0;
        LinkError error = lane_count() == 1 ? link_check(sample->link) : link_check_lanes(sample->link);
        assert(error == LINK_ERROR_NONE);
        if (worker == 0 && iteration != 0) sample->times[iteration - 1] = now() - start;
    }
}
int main(int argc, char** argv)
{
    assert(argc == 2);
    uint32_t functions = (uint32_t)strtoul(argv[1], NULL, 10);
    LinkProgramOptions options = link_program_default_options();
    options.functions = functions;
    options.units = (functions + 199) / 200;
    LinkProgram program;
    assert(link_program_generate(&program, options));
    Sample sample = { .link = &program.link };
    const uint32_t cpus[] = { 2, 0, 1, 3 };
    for (uint32_t lanes = 1; lanes <= 4; lanes += 3) {
        assert(lane_run(lanes, check_sample, &sample, cpus));
        printf("%u %u %u %u", functions, program.link.atoms.count - 1, program.link.fixups.count - 1, lanes);
        for (size_t i = 0; i < BUSTER_ARRAY_LENGTH(sample.times); ++i) printf(" %llu", (unsigned long long)sample.times[i]);
        puts("");
    }
    link_program_release(&program);
    return 0;
}
