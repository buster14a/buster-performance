// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Inserted into one private source copy. All selection is on compiler inputs and state.
// An optional append-only hit log in the run directory is never a condition for injection.
#define BUSTER_C2_IDENT(id, name) \
    (eng->ident_str_len[(id)] == sizeof(name) - 1u && memcmp(wf_ident_ptr(eng, (id)), (name), sizeof(name) - 1u) == 0)
#define BUSTER_C2_SYMBOL(name) \
    (st_name != 0u && strtab_w - st_name == sizeof(name) && memcmp(strtab_dst + st_name, (name), sizeof(name)) == 0)

static bool c2_hit(const WfEngine* eng)
{
    const char* leaf = eng->in_file;
    bool match = false;
    if (!BUSTER_WF_OPT && !BUSTER_WF_CXX && leaf != NULL)
    {
        for (const char* p = leaf; *p != '\0'; p += 1)
        {
            if (*p == '/')
            {
                leaf = p + 1;
            }
        }
        match = strlen(leaf) == sizeof(BUSTER_C2_FILE) - 1u && memcmp(leaf, BUSTER_C2_FILE, sizeof(BUSTER_C2_FILE)) == 0;
        if (match)
        {
            const int fd = wf_sys_open2("c2.hits", O_WRONLY | O_APPEND | O_CLOEXEC);
            if (fd >= 0)
            {
                (void)wf_sys_write(fd, BUSTER_C2_ID "\n", sizeof(BUSTER_C2_ID));
                (void)wf_sys_close(fd);
            }
        }
    }
    return match;
}
