// Does an unwinder still find FDEs when crtbegin's frame registration is wrapped to a no-op? _Unwind_Backtrace
// walks the stack through the FDEs; with no FDE found it stops after the first frame.
#include <stdio.h>
#include <unwind.h>

void __wrap___register_frame_info(const void* begin, void* object);
void* __wrap___deregister_frame_info(const void* begin);
void __wrap___register_frame_info(const void* begin, void* object) { (void)begin; (void)object; }
void* __wrap___deregister_frame_info(const void* begin) { (void)begin; return NULL; }

static _Unwind_Reason_Code step(struct _Unwind_Context* ctx, void* arg)
{
    (void)ctx;
    *(int*)arg += 1;
    return _URC_NO_REASON;
}

__attribute__((noinline)) static int depth3(void) { int n = 0; _Unwind_Backtrace(step, &n); return n; }
__attribute__((noinline)) static int depth2(void) { return depth3() + 0 * __LINE__; }
__attribute__((noinline)) static int depth1(void) { return depth2() + 0 * __LINE__; }

int main(void)
{
    printf("frames %d\n", depth1());
    return 0;
}
