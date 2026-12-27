// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Run after a complete local build trace, in its isolated export.
// A compile fingerprint cannot establish that the gate's tests passed.
// This executes local compiler arguments. Never feed it a downloaded trace.
#define _POSIX_C_SOURCE 200809L
#include <errno.h>
#include <limits.h>
#include <openssl/evp.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

static void check(int ok, const char* message)
{
    if (!ok)
    {
        fprintf(stderr, "inputs failed at %s\n", message);
        exit(1);
    }
}

static EVP_MD_CTX* begin(void)
{
    EVP_MD_CTX* hash = EVP_MD_CTX_new();
    check(hash != NULL && EVP_DigestInit_ex(hash, EVP_sha256(), NULL) == 1, "digest init");
    return hash;
}

static void field(EVP_MD_CTX* hash, const char* value)
{
    check(EVP_DigestUpdate(hash, value, strlen(value) + 1) == 1, "field");
}

static void finish(EVP_MD_CTX* hash, char hex[65])
{
    unsigned char bytes[EVP_MAX_MD_SIZE];
    unsigned size;
    check(EVP_DigestFinal_ex(hash, bytes, &size) == 1 && size == 32, "digest");
    EVP_MD_CTX_free(hash);
    for (unsigned i = 0; i < size; i += 1)
    {
        snprintf(hex + 2 * i, 3, "%02x", bytes[i]);
    }
}

static void file_hash(const char* path, char hex[65])
{
    EVP_MD_CTX* hash = begin();
    unsigned char buffer[65536];
    FILE* file = fopen(path, "rb");
    check(file != NULL, path);
    size_t read_size;
    do
    {
        read_size = fread(buffer, 1, sizeof(buffer), file);
        if (read_size)
        {
            check(EVP_DigestUpdate(hash, buffer, read_size) == 1, path);
        }
    }
    while (read_size == sizeof(buffer));
    const bool complete = feof(file) && !ferror(file);
    check(fclose(file) == 0 && complete, path);
    finish(hash, hex);
}

static void set(const char* key, const char* value)
{
    const int status = strcmp(value, "(unset)") == 0 ? unsetenv(key) : setenv(key, value, 1);
    check(status == 0, key);
}

static void preprocess(char** args, size_t count, size_t output)
{
    const pid_t child = fork();
    check(child >= 0, "fork");
    if (child == 0)
    {
        args[output] = "/tmp/local-6507.i";
        args[count++] = "-E";
        args[count++] = "-Qunused-arguments";
        args[count++] = "-MD";
        args[count++] = "-MF";
        args[count++] = "/tmp/local-6507.d";
        args[count++] = "-MT";
        args[count++] = "deps";
        args[count] = NULL;
        execv(args[0], args);
        _exit(125);
    }
    int status;
    pid_t waited;
    do
    {
        waited = waitpid(child, &status, 0);
    }
    while (waited < 0 && errno == EINTR);
    check(waited == child && WIFEXITED(status) && WEXITSTATUS(status) == 0, args[output]);
}

static size_t dependencies(FILE* mapping, const char* target, char result[65])
{
    EVP_MD_CTX* hash = begin();
    char word[PATH_MAX];
    FILE* deps = fopen("/tmp/local-6507.d", "r");
    check(deps != NULL && fscanf(deps, "%4095s", word) == 1 && strcmp(word, "deps:") == 0, "deps");
    size_t count = 0;
    while (fscanf(deps, "%4095s", word) == 1)
    {
        if (strcmp(word, "\\") != 0)
        {
            // Restrict to the simple absolute paths in these exports.
            check(word[0] == '/' && strpbrk(word, "\\$#") == NULL, word);
            char content[65];
            file_hash(word, content);
            field(hash, word);
            field(hash, content);
            fprintf(mapping, "%s\t%s\t%s\n", target, content, word);
            count += 1;
        }
    }
    check(count && !ferror(deps) && !fclose(deps), "dependency list");
    finish(hash, result);
    return count;
}

static void inspect(FILE* mapping, char** fields, size_t count, const char* root)
{
    size_t output = 0;
    for (size_t i = 5; i < count; i += 1)
    {
        if (strcmp(fields[i], "-o") == 0)
        {
            check(!output && i + 1 < count, "-o");
            output = i + 1;
        }
    }
    if (output != 0)
    {
        const char* source = fields[output - 2];
        const char* path = fields[output];
        const char* ext = strrchr(source, '.');
        check(ext != NULL && (!strcmp(ext, ".o") || !strcmp(ext, ".c")), source);
        check(!strncmp(path, root, strlen(root)) && path[strlen(root)] == '/', path);
        const char* target = path + strlen(root) + 1;
        check(target[0] && !strchr(target, '/'), path);
        char binary[65];
        file_hash(path, binary);
        if (!strcmp(ext, ".c"))
        {
            // Only the -o directory is elided. Preserve argv[0], argument
            // boundaries, order, basename, source paths, cwd and host tier.
            EVP_MD_CTX* hash = begin();
            field(hash, fields[0]);
            field(hash, fields[3]);
            for (size_t i = 4; i < count; i += 1)
            {
                field(hash, i == output ? target : fields[i]);
            }
            char command[65];
            char files[65];
            char expanded[65];
            finish(hash, command);
            set("BUSTER_HOST_ARCH", fields[1]);
            set("BUSTER_SANITIZER", fields[2]);
            set("BUSTER_WF_HOST_TIER", fields[3]);
            preprocess(fields + 4, count - 4, output - 4);
            const size_t total = dependencies(mapping, target, files);
            file_hash("/tmp/local-6507.i", expanded);
            check(!unlink("/tmp/local-6507.d") && !unlink("/tmp/local-6507.i"), "temporary output");
            printf("%s\t%s\t%zu\t%s\t%s\t%s\n", target, command, total, files, expanded, binary);
        }
        else
        {
            printf("%s\tlink\t0\t-\t-\t%s\n", target, binary);
        }
    }
}

int main(int argc, char** argv)
{
    check(argc == 4 && (!strcmp(argv[1], "/dev/shm/wf_gates") || !strcmp(argv[1], "/dev/shm/wf_gates_v3")),
          "usage: inputs TMP-DIR TRUSTED-LOCAL-TRACE DEPENDENCIES");
    char cwd[PATH_MAX];
    const char* compiler = getenv("BUSTER_TRACE_CLANG");
    check(compiler != NULL && getcwd(cwd, sizeof(cwd)) != NULL, "compiler or cwd");
    FILE* trace = fopen(argv[2], "r");
    FILE* mapping = fopen(argv[3], "wx");
    check(trace && mapping, "trace or mapping");
    char line[32768];
    while (fgets(line, sizeof(line), trace))
    {
        char* fields[256];
        size_t count = 0;
        const size_t length = strlen(line);
        check(length > 1 && line[length - 1] == '\n', "incomplete trace");
        line[length - 1] = 0;
        fields[count++] = line;
        for (size_t i = 0; i < length - 1; i += 1)
        {
            if (line[i] == '\t')
            {
                check(count < 248, "argument count");
                line[i] = 0;
                fields[count++] = line + i + 1;
            }
        }
        check(count >= 6 && !strcmp(fields[0], cwd) && !strcmp(fields[4], compiler), "unexpected trace");
        inspect(mapping, fields, count, argv[1]);
    }
    check(!ferror(trace) && !fclose(trace) && !ferror(mapping) && !fclose(mapping), "trace IO");
    check(!ferror(stdout) && !fflush(stdout), "stdout");
    return 0;
}
