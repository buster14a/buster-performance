// Buckets `perf script -F comm,ip,sym` samples (kernel call chains, innermost frame first) of one command by the
// reason the kernel was entered: each system call, each kind of page fault, execve, exit, interrupts (buster#5673).
// usage: perf script -i DATA -F comm,ip,sym | kbucket COMM > buckets.tsv
// Output: "K <bucket> <kind> <leaf> <samples>" for kernel samples, "U <symbol> - - <samples>" for user ones, tab-separated.
// With COMM "ALL" (a profile of a whole CPU) every command's samples are kept and each row starts with the command.
// Chains through perf's own mmap, exec, fork and comm events are the bucket "tool:perf".
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>

enum { MAX_FRAMES = 256, SYM_BYTES = 96 };

typedef struct
{
    char text[224];
} Key;

static Key* keys;
static size_t key_count;
static size_t key_capacity;

static void key_add(const char* text)
{
    if (key_count == key_capacity)
    {
        key_capacity = key_capacity == 0 ? 65536 : key_capacity * 2;
        keys = realloc(keys, key_capacity * sizeof(Key));
        if (keys == NULL)
        {
            fprintf(stderr, "kbucket: out of memory\n");
            exit(1);
        }
    }
    snprintf(keys[key_count].text, sizeof(keys[key_count].text), "%s", text);
    key_count += 1;
}

static int key_compare(const void* a, const void* b)
{
    return strcmp(((const Key*)a)->text, ((const Key*)b)->text);
}

static bool has(char frames[][SYM_BYTES], int count, const char* name)
{
    bool found = false;
    for (int i = 0; i < count && !found; i += 1)
    {
        found = strcmp(frames[i], name) == 0;
    }
    return found;
}

static bool starts(const char* text, const char* prefix)
{
    return strncmp(text, prefix, strlen(prefix)) == 0;
}

static bool has_prefix(char frames[][SYM_BYTES], int count, const char* prefix)
{
    bool found = false;
    for (int i = 0; i < count && !found; i += 1)
    {
        found = starts(frames[i], prefix);
    }
    return found;
}

// The kind of memory-management work in a chain, or "-" when it has none.
static const char* mm_kind(char frames[][SYM_BYTES], int count)
{
    const char* kind = "-";
    if (has(frames, count, "do_huge_pmd_anonymous_page"))
    {
        kind = "anon-huge";
    }
    else if (has(frames, count, "do_huge_pmd_wp_page"))
    {
        kind = "huge-wp";
    }
    else if (has(frames, count, "do_anonymous_page"))
    {
        kind = "anon-4k";
    }
    else if (has(frames, count, "do_wp_page"))
    {
        kind = "wp";
    }
    else if (has(frames, count, "shmem_fault"))
    {
        kind = "shmem";
    }
    else if (has(frames, count, "filemap_map_pages"))
    {
        kind = "file-map";
    }
    else if (has(frames, count, "do_fault") || has(frames, count, "filemap_fault"))
    {
        kind = "file-other";
    }
    else if (has(frames, count, "handle_mm_fault"))
    {
        kind = "mm-other";
    }
    return kind;
}

// frames[0] is the innermost frame; kernel frames come first, user frames after them.
static void classify(const char* comm, char frames[][SYM_BYTES], bool* is_kernel, int count)
{
    char text[224];
    char row[224];
    int kernel_count = 0;
    while (kernel_count < count && is_kernel[kernel_count])
    {
        kernel_count += 1;
    }
    if (kernel_count == 0)
    {
        snprintf(text, sizeof(text), "U\t%s\t-\t-", count > 0 ? frames[0] : "[none]");
    }
    else
    {
        const char* const root = frames[kernel_count - 1];
        const char* const leaf = frames[0];
        const char* const kind = mm_kind(frames, kernel_count);
        char bucket[SYM_BYTES + 16];
        if (has(frames, kernel_count, "perf_event_mmap") || has(frames, kernel_count, "perf_event_exec") || has(frames, kernel_count, "perf_event_fork") || has(frames, kernel_count, "perf_event_comm") || has(frames, kernel_count, "perf_event_exit_task") || has(frames, kernel_count, "perf_event_namespaces"))
        {
            snprintf(bucket, sizeof(bucket), "tool:perf");
        }
        else if (has_prefix(frames, kernel_count, "asm_sysvec_") || has_prefix(frames, kernel_count, "asm_common_interrupt") || has_prefix(frames, kernel_count, "sysvec_") || has(frames, kernel_count, "handle_softirqs"))
        {
            // An interrupt, whatever it interrupted; the kernel's deferred frees (RCU callbacks) run in its soft interrupt.
            snprintf(bucket, sizeof(bucket), "%s", has(frames, kernel_count, "rcu_core") || has(frames, kernel_count, "rcu_do_batch") ? "irq:rcu-callbacks" : "irq");
        }
        else if (has(frames, kernel_count, "do_idle"))
        {
            snprintf(bucket, sizeof(bucket), "idle");
        }
        else if (has(frames, kernel_count, "process_one_work"))
        {
            int at = kernel_count - 1;
            while (at > 0 && strcmp(frames[at], "process_one_work") != 0)
            {
                at -= 1;
            }
            snprintf(bucket, sizeof(bucket), "work:%s", at > 0 ? frames[at - 1] : "?");
        }
        else if (starts(root, "entry_SYSCALL_64"))
        {
            // The frame inside do_syscall_64 (past x64_sys_call) names the call.
            int at = kernel_count - 1;
            while (at >= 0 && (starts(frames[at], "entry_SYSCALL_64") || strcmp(frames[at], "do_syscall_64") == 0 || strcmp(frames[at], "x64_sys_call") == 0))
            {
                at -= 1;
            }
            const char* name = at >= 0 ? frames[at] : "(entry)";
            static const char* const prefixes[] = { "__x64_sys_", "__do_sys_", "__se_sys_", "ksys_", "do_sys_" };
            for (size_t i = 0; i < sizeof(prefixes) / sizeof(prefixes[0]); i += 1)
            {
                if (starts(name, prefixes[i]))
                {
                    name += strlen(prefixes[i]);
                    break;
                }
            }
            if (strcmp(name, "vm_mmap_pgoff") == 0 || strcmp(name, "mmap_pgoff") == 0)
            {
                name = "mmap";
            }
            if (has(frames, kernel_count, "do_exit") || has(frames, kernel_count, "do_group_exit"))
            {
                const char* part = "other";
                if (has(frames, kernel_count, "exit_mmap") || has(frames, kernel_count, "__mmput") || has(frames, kernel_count, "mmput"))
                {
                    part = "mm";
                }
                else if (has(frames, kernel_count, "exit_files") || has(frames, kernel_count, "__fput") || has(frames, kernel_count, "task_work_run"))
                {
                    part = "files";
                }
                snprintf(bucket, sizeof(bucket), "exit:%s", part);
            }
            else if (has(frames, kernel_count, "syscall_exit_to_user_mode") || has(frames, kernel_count, "syscall_exit_work") || has(frames, kernel_count, "task_work_run"))
            {
                snprintf(bucket, sizeof(bucket), "sys-return-work");
            }
            else
            {
                snprintf(bucket, sizeof(bucket), "sys:%s", name);
            }
        }
        else if (strcmp(root, "asm_exc_page_fault") == 0 || strcmp(root, "exc_page_fault") == 0)
        {
            snprintf(bucket, sizeof(bucket), "fault");
        }
        else if (starts(root, "asm_sysvec_") || starts(root, "asm_common_interrupt") || starts(root, "sysvec_") || starts(root, "common_interrupt"))
        {
            snprintf(bucket, sizeof(bucket), "irq");
        }
        else if (starts(root, "ret_from_fork"))
        {
            snprintf(bucket, sizeof(bucket), "fork-return");
        }
        else
        {
            snprintf(bucket, sizeof(bucket), "other:%s", root);
        }
        snprintf(text, sizeof(text), "K\t%s\t%s\t%s", bucket, kind, leaf);
    }
    if (comm != NULL)
    {
        snprintf(row, sizeof(row), "%.40s\t%.180s", comm, text);
        key_add(row);
    }
    else
    {
        key_add(text);
    }
}

int main(int argc, char** argv)
{
    int result = 0;
    if (argc != 2)
    {
        fprintf(stderr, "usage: kbucket COMM < perf-script-output\n");
        result = 2;
    }
    else
    {
        static char frames[MAX_FRAMES][SYM_BYTES];
        static bool is_kernel[MAX_FRAMES];
        static char line[4096];
        int count = 0;
        bool wanted = false;
        const bool all = strcmp(argv[1], "ALL") == 0;
        static char comm_now[64];
        bool open = false;
        while (true)
        {
            const bool got = fgets(line, sizeof(line), stdin) != NULL;
            const bool blank = !got || line[0] == '\n';
            const bool frame = got && !blank && (line[0] == '\t' || line[0] == ' ');
            if (frame && open)
            {
                unsigned long long address = 0;
                char symbol[SYM_BYTES] = "[unknown]";
                if (sscanf(line, " %llx %95s", &address, symbol) >= 1 && count < MAX_FRAMES)
                {
                    snprintf(frames[count], SYM_BYTES, "%s", symbol);
                    is_kernel[count] = address >= 0xffff800000000000ull;
                    count += 1;
                }
            }
            else if (!blank)
            {
                // A sample's header line: the command name.
                char comm[64] = "";
                (void)sscanf(line, "%63s", comm);
                wanted = all || strcmp(comm, argv[1]) == 0;
                snprintf(comm_now, sizeof(comm_now), "%s", comm);
                open = true;
                count = 0;
            }
            if (blank && open)
            {
                if (wanted)
                {
                    classify(all ? comm_now : NULL, frames, is_kernel, count);
                }
                open = false;
                count = 0;
            }
            if (!got)
            {
                break;
            }
        }
        qsort(keys, key_count, sizeof(Key), key_compare);
        size_t at = 0;
        while (at < key_count)
        {
            size_t end = at + 1;
            while (end < key_count && strcmp(keys[end].text, keys[at].text) == 0)
            {
                end += 1;
            }
            printf("%s\t%zu\n", keys[at].text, end - at);
            at = end;
        }
    }
    return result;
}
