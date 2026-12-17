// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Standalone C tool: tests clang -fsyntax-only isolation of every .c shard prefixed ONLY by the .h preamble.
#define _GNU_SOURCE
#include <errno.h>
#include <fcntl.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>

typedef struct ShardItem {
    uint32_t node_id;
    char req_name[256];
    char resolved_path[512];
    uint32_t raw_bytes;
    uint64_t exp_toks;
    bool is_tail;
} ShardItem;

static char* read_entire_file(const char* path, size_t* out_len)
{
    FILE* f = fopen(path, "rb");
    if (!f) return NULL;
    fseek(f, 0, SEEK_END);
    long sz = ftell(f);
    fseek(f, 0, SEEK_SET);
    char* buf = (char*)malloc((size_t)sz + 1u);
    if (!buf) { fclose(f); return NULL; }
    size_t got = fread(buf, 1u, (size_t)sz, f);
    buf[got] = '\0';
    fclose(f);
    if (out_len) *out_len = got;
    return buf;
}

static bool build_h_preamble_and_tail(const char* root_path, bool hoist_all_h,
                                      char** out_pre, char** out_tail)
{
    size_t n = 0u;
    char* src = read_entire_file(root_path, &n);
    if (!src) return false;
    char* pre = (char*)malloc(n + 4096u);
    char* tail = (char*)malloc(n + 4096u);
    size_t plen = 0u, tlen = 0u;
    bool seen_c = false;
    bool in_tail = false;

    // Find last top-level #include line to know where root tail starts
    size_t last_inc_end = 0u;
    const char* p = src;
    while (*p)
    {
        const char* nl = strchr(p, '\n');
        size_t llen = nl ? (size_t)(nl - p + 1) : strlen(p);
        const char* q = p;
        while (q < p + llen && (*q == ' ' || *q == '\t')) q++;
        if (q + 8 < p + llen && strncmp(q, "#include", 8) == 0)
        {
            // Only count top-level file includes in the header/unity block (before real code)
            if ((size_t)(p - src) < 65536u)
            {
                last_inc_end = (size_t)((p + llen) - src);
            }
        }
        p += llen;
    }

    p = src;
    while (*p)
    {
        const char* nl = strchr(p, '\n');
        size_t llen = nl ? (size_t)(nl - p + 1) : strlen(p);
        size_t off = (size_t)(p - src);
        if (off >= last_inc_end)
        {
            in_tail = true;
        }
        if (in_tail)
        {
            memcpy(tail + tlen, p, llen);
            tlen += llen;
        }
        else
        {
            const char* q = p;
            while (q < p + llen && (*q == ' ' || *q == '\t')) q++;
            bool is_inc = (q + 8 < p + llen && strncmp(q, "#include", 8) == 0);
            bool is_c_inc = false;
            if (is_inc)
            {
                const char* dotc = strstr(q, ".c\"");
                if (dotc && dotc < p + llen) is_c_inc = true;
            }
            if (is_c_inc)
            {
                seen_c = true;
            }
            else if (!seen_c || (hoist_all_h && is_inc))
            {
                memcpy(pre + plen, p, llen);
                plen += llen;
            }
        }
        p += llen;
    }
    pre[plen] = '\0';
    tail[tlen] = '\0';
    free(src);
    *out_pre = pre;
    *out_tail = tail;
    return true;
}

static int run_clang_syntax(const char* clang_bin, const char* wdir, const char* wrapper_c,
                            char* first_err, size_t err_cap)
{
    int pipefd[2];
    if (pipe(pipefd) != 0) return -1;
    pid_t pid = fork();
    if (pid == 0)
    {
        close(pipefd[0]);
        dup2(pipefd[1], STDERR_FILENO);
        dup2(pipefd[1], STDOUT_FILENO);
        close(pipefd[1]);
        if (chdir(wdir) != 0) _exit(127);
        char* const av[] = {
            (char*)clang_bin, "-fsyntax-only", "-w", "-ferror-limit=3", "-O0", "-mcx16",
            "-DBUILD_DEBUG=1", "-D_GNU_SOURCE", "-D_USE_MATH_DEFINES",
            "-Dstrdup=_strdup", "-Dgnu_printf=printf", "-DLNX_WM_ICON=1",
            "-DBUILD_GIT_HASH=\"5b0d5f6\"",
            "-DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103",
            "-nostdinc", "-I../src", "-I../local",
            "-I../../headers/gui/freetype2", "-I../../headers/gui/libpng16",
            "-isystem", "../../headers/gui", "-isystem", "../../headers/clang", "-isystem", "../../headers/system",
            (char*)wrapper_c, NULL
        };
        execv(clang_bin, av);
        _exit(127);
    }
    close(pipefd[1]);
    char buf[4096];
    size_t got = 0u;
    ssize_t r;
    while ((r = read(pipefd[0], buf + got, sizeof(buf) - 1u - got)) > 0)
    {
        got += (size_t)r;
        if (got >= sizeof(buf) - 1u) break;
    }
    buf[got] = '\0';
    close(pipefd[0]);
    int st = 0;
    waitpid(pid, &st, 0);
    first_err[0] = '\0';
    if (!WIFEXITED(st) || WEXITSTATUS(st) != 0)
    {
        // Extract first "error:" line
        char* line = buf;
        while (line && *line)
        {
            char* nl = strchr(line, '\n');
            if (nl) *nl = '\0';
            if (strstr(line, "error:") != NULL)
            {
                snprintf(first_err, err_cap, "%s", line);
                // sanitize tabs
                for (char* c = first_err; *c; c++) if (*c == '\t' || *c == '\r') *c = ' ';
                break;
            }
            if (!nl) break;
            line = nl + 1;
        }
        if (!first_err[0] && got > 0u)
        {
            snprintf(first_err, err_cap, "%.200s", buf);
            for (char* c = first_err; *c; c++) if (*c == '\n' || *c == '\t' || *c == '\r') *c = ' ';
        }
        return WIFEXITED(st) ? WEXITSTATUS(st) : 1;
    }
    return 0;
}

int main(int argc, char** argv)
{
    if (argc < 7)
    {
        fprintf(stderr, "usage: %s CLANG WDIR ROOT_C INC_TREE_TSV MODE(top|leaf) HOIST_H(0|1)\n", argv[0]);
        return 2;
    }
    const char* clang_bin = argv[1];
    const char* wdir = argv[2];
    const char* root_c = argv[3];
    const char* tree_tsv = argv[4];
    const bool leaf_mode = (strcmp(argv[5], "leaf") == 0);
    const bool hoist_h = (atoi(argv[6]) != 0);

    char* pre = NULL;
    char* tail = NULL;
    if (!build_h_preamble_and_tail(root_c, hoist_h, &pre, &tail))
    {
        fprintf(stderr, "failed to read %s\n", root_c);
        return 1;
    }

    FILE* tf = fopen(tree_tsv, "r");
    if (!tf) { fprintf(stderr, "failed to open %s\n", tree_tsv); return 1; }
    ShardItem items[1024];
    uint32_t nitems = 0u;
    char line[2048];
    if (!fgets(line, sizeof(line), tf)) { fclose(tf); return 1; }
    while (fgets(line, sizeof(line), tf))
    {
        uint32_t nid, depth, seq, top_n, leaf_n, is_c, h_after, mapped, raw_b, bdepth;
        int parent, dir_idx;
        unsigned long long ltok, etok;
        char status[32], ext[32], req[256], res[512];
        int m = sscanf(line, "%u\t%d\t%u\t%u\t%31[^\t]\t%31[^\t]\t%u\t%u\t%u\t%u\t%u\t%u\t%d\t%u\t%llu\t%llu\t%255[^\t]\t%511[^\n]",
                       &nid, &parent, &depth, &seq, status, ext, &top_n, &leaf_n, &is_c, &h_after,
                       &mapped, &raw_b, &dir_idx, &bdepth, &ltok, &etok, req, res);
        if (m < 18 || is_c == 0u) continue;
        bool take = false;
        bool is_tail = (strcmp(status, "ROOT_TAIL") == 0);
        if (is_tail) take = true;
        else if (!leaf_mode && depth == 1u && strcmp(status, "ENTERED") == 0) take = true;
        else if (leaf_mode && nid == leaf_n && strcmp(status, "ENTERED") == 0 && ltok > 0u) take = true;
        if (take && nitems < 1024u)
        {
            items[nitems].node_id = nid;
            snprintf(items[nitems].req_name, sizeof(items[nitems].req_name), "%s", req);
            snprintf(items[nitems].resolved_path, sizeof(items[nitems].resolved_path), "%s", res);
            items[nitems].raw_bytes = raw_b;
            items[nitems].exp_toks = (uint64_t)etok;
            items[nitems].is_tail = is_tail;
            nitems += 1u;
        }
    }
    fclose(tf);

    // Put temp wrapper inside wdir/../src/ so relative includes behave identically to root_c?
    // Wait: for lnk.c, root_c is ../src/linker/lnk.c so #include "lnk_log.h" resolves relative to ../src/linker/!
    // We MUST put wrapper in /dev/shm and add -I<dir of root_c>, OR pass #line 1 "<root_c>"!
    // Even better: strip "../src/" prefix from resolved_path to get clean include path relative to -I../src!
    char wrap_path[512];
    snprintf(wrap_path, sizeof(wrap_path), "/dev/shm/c5290_iso_%d.c", (int)getpid());

    // Compute root_dir for -I if root_c is in a subdir like linker/
    // Actually #line 1 "<root_c>" doesn't change relative dir in clang; instead include relative to root_c or add -I?
    // Notice: if we put the wrapper next to root_c? NO! NEVER write inside the corpus tree!
    // Instead, in pre we can rewrite quoted includes of root_c's own dir if needed, OR pass resolved path!
    // Wait: lnk.c is in ../src/linker/lnk.c and includes "lnk_log.h" -> clang with -I../src/linker finds it!
    // Even cleaner: check if root_c contains "/linker/"; if so pass -I../src/linker (handled by checking dir of root_c).
    // Let's handle that cleanly by inspecting root_c's directory!
    char root_dir[512];
    snprintf(root_dir, sizeof(root_dir), "%s", root_c);
    char* sl = strrchr(root_dir, '/');
    if (sl) *sl = '\0'; else snprintf(root_dir, sizeof(root_dir), ".");

    printf("node_id\tresult\traw_bytes\texp_toks\tpath\tfirst_error\n");
    uint32_t pass_cnt = 0u, fail_cnt = 0u;
    uint64_t pass_toks = 0u, fail_toks = 0u;
    for (uint32_t i = 0u; i < nitems; i += 1u)
    {
        FILE* wf = fopen(wrap_path, "wb");
        if (!wf) return 1;
        // Write preamble (with root_dir prefix for bare local headers if needed? Actually add #include with full path!)
        fwrite(pre, 1u, strlen(pre), wf);
        fprintf(wf, "\n");
        if (items[i].is_tail)
        {
            fwrite(tail, 1u, strlen(tail), wf);
        }
        else
        {
            // resolved_path is relative to wdir (e.g. "../src/base/base_inc.c"); compute absolute path!
            char abs_inc[1024];
            if (items[i].resolved_path[0] == '/')
                snprintf(abs_inc, sizeof(abs_inc), "%s", items[i].resolved_path);
            else
                snprintf(abs_inc, sizeof(abs_inc), "%s/%s", wdir, items[i].resolved_path);
            fprintf(wf, "#include \"%s\"\n", abs_inc);
        }
        fclose(wf);

        // If root_c is linker/lnk.c, copy wrap_path? Wait: clang searches -I../src/linker if we add it!
        // Let's pass -I<root_dir> via a tiny helper below!
        char err[512];
        // Fork clang with -I<root_dir> too
        int pipefd[2];
        if (pipe(pipefd) != 0) return 1;
        pid_t pid = fork();
        if (pid == 0)
        {
            close(pipefd[0]);
            dup2(pipefd[1], STDERR_FILENO);
            dup2(pipefd[1], STDOUT_FILENO);
            close(pipefd[1]);
            if (chdir(wdir) != 0) _exit(127);
            char inc_root[544];
            snprintf(inc_root, sizeof(inc_root), "-I%s", root_dir);
            char* const av[] = {
                (char*)clang_bin, "-fsyntax-only", "-w", "-ferror-limit=3", "-O0", "-mcx16",
                "-DBUILD_DEBUG=1", "-D_GNU_SOURCE", "-D_USE_MATH_DEFINES",
                "-Dstrdup=_strdup", "-Dgnu_printf=printf", "-DLNX_WM_ICON=1",
                "-DBUILD_GIT_HASH=\"5b0d5f6\"",
                "-DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103",
                "-nostdinc", inc_root, "-I../src", "-I../local",
                "-I../../headers/gui/freetype2", "-I../../headers/gui/libpng16",
                "-isystem", "../../headers/gui", "-isystem", "../../headers/clang", "-isystem", "../../headers/system",
                wrap_path, NULL
            };
            execv(clang_bin, av);
            _exit(127);
        }
        close(pipefd[1]);
        char buf[4096];
        size_t got = 0u;
        ssize_t r;
        while ((r = read(pipefd[0], buf + got, sizeof(buf) - 1u - got)) > 0)
        {
            got += (size_t)r;
            if (got >= sizeof(buf) - 1u) break;
        }
        buf[got] = '\0';
        close(pipefd[0]);
        int st = 0;
        waitpid(pid, &st, 0);
        int rc = (WIFEXITED(st) && WEXITSTATUS(st) == 0) ? 0 : 1;
        err[0] = '\0';
        if (rc != 0)
        {
            char* ln = buf;
            while (ln && *ln)
            {
                char* nl = strchr(ln, '\n');
                if (nl) *nl = '\0';
                if (strstr(ln, "error:") != NULL)
                {
                    snprintf(err, sizeof(err), "%s", ln);
                    for (char* c = err; *c; c++) if (*c == '\t' || *c == '\r') *c = ' ';
                    break;
                }
                if (!nl) break;
                ln = nl + 1;
            }
            if (!err[0] && got > 0u)
            {
                snprintf(err, sizeof(err), "%.200s", buf);
                for (char* c = err; *c; c++) if (*c == '\n' || *c == '\t' || *c == '\r') *c = ' ';
            }
            fail_cnt += 1u;
            fail_toks += items[i].exp_toks;
        }
        else
        {
            pass_cnt += 1u;
            pass_toks += items[i].exp_toks;
        }
        printf("%u\t%s\t%u\t%llu\t%s\t%s\n",
               items[i].node_id, rc == 0 ? "PASS" : "FAIL",
               items[i].raw_bytes, (unsigned long long)items[i].exp_toks,
               items[i].resolved_path, err);
    }
    unlink(wrap_path);
    fprintf(stderr, "SUMMARY mode=%s hoist_h=%d total=%u pass=%u fail=%u pass_toks=%llu fail_toks=%llu\n",
            leaf_mode ? "leaf" : "top", hoist_h ? 1 : 0, nitems, pass_cnt, fail_cnt,
            (unsigned long long)pass_toks, (unsigned long long)fail_toks);
    free(pre);
    free(tail);
    (void)run_clang_syntax;
    return 0;
}
