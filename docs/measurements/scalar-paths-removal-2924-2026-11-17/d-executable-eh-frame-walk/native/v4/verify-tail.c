#include <sys/mman.h>
#include <unistd.h>

#define main measure_main
#include "measure.c"
#undef main

int main(void)
{
    const uint64_t page = (uint64_t)sysconf(_SC_PAGESIZE);
    uint8_t* guard = mmap(0, 2 * page, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    bool ok = guard != MAP_FAILED && mprotect(guard + page, page, PROT_NONE) == 0;
    if (ok)
    {
        uint8_t* bytes = guard + page - 4;
        uint64_t size = 4;
        FixupId begin = 0;
        uint32_t fixups = 0;
        const Link link = {
            .atoms = {
                .bytes = &bytes,
                .size = &size,
                .fixup_begin = &begin,
                .fixup_count = &fixups,
            },
        };
        ok = executable_eh_frame_walk_base(&link, 0, 0, 0, 0) == 0 && executable_eh_frame_walk_head(&link, 0, 0, 0, 0) == 0;
    }
    if (guard != MAP_FAILED)
    {
        munmap(guard, 2 * page);
    }
    return ok ? 0 : 1;
}
