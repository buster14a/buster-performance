// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Capture wf_gates' actual Clang argument boundaries before exec. Compile with
// -include PATH/TO/wf_gates.c -Wl,--wrap=execvp,--wrap=main. No synthetic child successes.
// A trace is evidence only alongside the gate's successful exit and full table.
int __real_execvp(const char* file, char* const argv[]);
int __real_main(int argc, char** argv);
static bool trace_fixture;

int __wrap_main(int argc, char** argv)
{
    // --fixture execs a fresh copy. Its initial gate label is also "build".
    trace_fixture = argc > 1 && strcmp(argv[1], "--fixture") == 0;
    return __real_main(argc, argv);
}

static void trace_field(char* line, size_t capacity, size_t* used, const char* field)
{
    const char* value = field != NULL ? field : "(unset)";
    const size_t size = strlen(value);
    if (strpbrk(value, "\r\n\t") != NULL || size + 1 > capacity - *used)
    {
        _exit(125);
    }
    memcpy(line + *used, value, size);
    *used += size;
    line[(*used)++] = '\t';
}

int __wrap_execvp(const char* file, char* const argv[])
{
    const char* path = getenv("BUSTER_TRACE");
    const char* clang = getenv("BUSTER_TRACE_CLANG");
    if (path == NULL || clang == NULL)
    {
        _exit(125);
    }
    if (!trace_fixture && strcmp(wf_gate_now, "build") == 0 && strcmp(file, clang) == 0)
    {
        char line[32768];
        char dir[PATH_MAX];
        size_t used = 0;
        if (!getcwd(dir, sizeof(dir)))
        {
            _exit(125);
        }
        trace_field(line, sizeof(line), &used, dir);
        trace_field(line, sizeof(line), &used, getenv("BUSTER_HOST_ARCH"));
        trace_field(line, sizeof(line), &used, getenv("BUSTER_SANITIZER"));
        trace_field(line, sizeof(line), &used, getenv("BUSTER_WF_HOST_TIER"));
        for (size_t i = 0; argv[i] != NULL; ++i)
        {
            trace_field(line, sizeof(line), &used, argv[i]);
        }
        line[used - 1] = '\n';
        const int fd = open(path, O_WRONLY | O_APPEND | O_CLOEXEC | O_NOFOLLOW);
        if (fd < 0 || write(fd, line, used) != (ssize_t)used || close(fd) != 0)
        {
            _exit(125);
        }
    }
    return __real_execvp(file, argv);
}
