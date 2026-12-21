// Disposable census code (address map of engine storage); never part of the product.
static char wf_addrmap_buf[1u << 17];
static uint32_t wf_addrmap_len;
static void wf_addrmap_hex(uint64_t v)
{
    static const char digits[] = "0123456789abcdef";
    for (int shift = 60; shift >= 0; shift -= 4)
    {
        wf_addrmap_buf[wf_addrmap_len++] = digits[(v >> shift) & 15u];
    }
}
static void wf_addrmap_line(const char* name, uint64_t field_addr, uint64_t field_size, uint64_t pointee)
{
    if (wf_addrmap_len + 128u < sizeof(wf_addrmap_buf))
    {
        for (const char* p = name; *p != 0; p += 1)
        {
            wf_addrmap_buf[wf_addrmap_len++] = *p;
        }
        wf_addrmap_buf[wf_addrmap_len++] = ' ';
        wf_addrmap_hex(field_addr);
        wf_addrmap_buf[wf_addrmap_len++] = ' ';
        wf_addrmap_hex(field_size);
        wf_addrmap_buf[wf_addrmap_len++] = ' ';
        wf_addrmap_hex(pointee);
        wf_addrmap_buf[wf_addrmap_len++] = '\n';
    }
}
#include "wf_addrmap_gen.h"
static void wf_addrmap_emit(WfEngine* e, const void* stack_probe)
{
    if (wf_sys_access("/dev/shm/wf-addrmap-on", 0) == 0)
    {
        wf_addrmap_dump(e);
        wf_addrmap_line("X.hot_slab", (uint64_t)(uintptr_t)e->hot_slab.base, e->hot_slab.size, e->hot_slab.used);
        wf_addrmap_line("X.slab", (uint64_t)(uintptr_t)e->slab.base, e->slab.size, e->slab.used);
        wf_addrmap_line("X.stack_probe", (uint64_t)(uintptr_t)stack_probe, 0u, 0u);
        (void)wf_sys_write(2, wf_addrmap_buf, wf_addrmap_len);
    }
}
