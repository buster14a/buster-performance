// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
// Offline record preparation: reads `git ls-files` paths on stdin and prints
// valid sweep manifests beside their direct or results raw directory and log.

#define _POSIX_C_SOURCE 200809L

#include <fcntl.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#define BUSTER_NAMES_PATH 4096u
#define BUSTER_NAMES_DERIVED (BUSTER_NAMES_PATH + 16u)
#define BUSTER_NAMES_SETTINGS 256u
#define BUSTER_NAMES_CORPORA 8u

static void names_add(char*** paths, size_t* count, size_t* capacity, const char* path)
{
    if (*count == *capacity)
    {
        const size_t next = *capacity == 0u ? 32u : *capacity * 2u;
        void* grown = next < *capacity || next > SIZE_MAX / sizeof(**paths) ? NULL : realloc(*paths, next * sizeof(**paths));
        if (grown == NULL)
        {
            fputs("names: out of memory\n", stderr);
            exit(1);
        }
        *paths = grown;
        *capacity = next;
    }
    const size_t length = strlen(path) + 1u;
    char* copy = malloc(length);
    if (copy == NULL)
    {
        fputs("names: out of memory\n", stderr);
        exit(1);
    }
    memcpy(copy, path, length);
    (*paths)[*count] = copy;
    *count += 1u;
}

static bool names_line(char* line, size_t capacity, bool* clean)
{
    size_t length = 0u;
    bool content = false;
    bool ok = true;
    int c = fgetc(stdin);
    while (c != EOF && c != '\n')
    {
        content = true;
        ok = ok && c != 0 && length + 1u < capacity;
        if (ok)
        {
            line[length] = (char)c;
            length += 1u;
        }
        c = fgetc(stdin);
    }
    line[length] = '\0';
    *clean = ok;
    return content || c == '\n';
}

static bool names_wanted(const char* path)
{
    const size_t length = strlen(path);
    bool safe = length != 0u && path[0] != '/' && path[length - 1u] != '/' &&
                strspn(path, "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789._/+-") == length;
    for (const char* at = path; safe && *at != '\0';)
    {
        const char* const slash = strchr(at, '/');
        const size_t part = slash != NULL ? (size_t)(slash - at) : strlen(at);
        safe = part != 0u && !(part == 1u && at[0] == '.') && !(part == 2u && at[0] == '.' && at[1] == '.');
        at += part + (slash != NULL ? 1u : 0u);
    }
    const char* const slash = safe ? strrchr(path, '/') : NULL;
    const char* const name = slash != NULL ? slash + 1 : path;
    const size_t directory = slash != NULL ? (size_t)(slash - path) : 0u;
    const size_t name_length = strlen(name);
    const bool raw_name = name_length >= 4u && strcmp(name + name_length - 4u, ".raw") == 0;
    const bool raw_directory = directory >= 3u && memcmp(path + directory - 3u, "raw", 3u) == 0 &&
                               (directory == 3u || path[directory - 4u] == '/');
    return safe && (strcmp(name, "manifest") == 0 || strcmp(name, "run.log") == 0 || (raw_name && raw_directory));
}

static bool names_corpora_valid(char* text)
{
    static const char* const known[] = {
        "sqlite3", "shell", "lua33", "musl1336", "ctest220", "raddbg", "radbin", "lnk", "headers",
    };
    const size_t length = strlen(text);
    bool ok = length != 0u && text[0] != ',' && text[length - 1u] != ',' && strstr(text, ",,") == NULL;
    uint32_t used = 0u;
    uint32_t count = 0u;
    char* rest = NULL;
    for (char* name = ok ? strtok_r(text, ",", &rest) : NULL; ok && name != NULL; name = strtok_r(NULL, ",", &rest))
    {
        bool found = false;
        for (size_t i = 0u; i < sizeof(known) / sizeof(known[0]); i += 1u)
        {
            if (strcmp(name, known[i]) == 0)
            {
                found = (used & (1u << i)) == 0u;
                used |= 1u << i;
            }
        }
        count += 1u;
        ok = found && count <= BUSTER_NAMES_CORPORA;
    }
    return ok && count >= 1u;
}

static bool names_settings(char* line)
{
    char* const one = strchr(line, ' ');
    char* const two = one != NULL ? strchr(one + 1, ' ') : NULL;
    char* const three = two != NULL ? strchr(two + 1, ' ') : NULL;
    bool ok = one != NULL && two != NULL && three != NULL && strchr(three + 1, ' ') == NULL;
    if (ok)
    {
        *one = '\0';
        *two = '\0';
        *three = '\0';
        ok = names_corpora_valid(line) && (strcmp(one + 1, "-") == 0 || strcmp(one + 1, "-O2") == 0) &&
             strspn(two + 1, "0123456789abcdef") == 40u && two[41] == '\0' &&
             strspn(three + 1, "0123456789abcdef") == 40u && three[41] == '\0';
    }
    return ok;
}

static bool names_manifest_ok(const char* path)
{
    char copy[BUSTER_NAMES_PATH];
    const size_t path_length = strlen(path);
    bool ok = path_length < sizeof(copy);
    if (ok)
    {
        memcpy(copy, path, path_length + 1u);
    }
    int folder = AT_FDCWD;
    int file = -1;
    for (char* at = copy; ok;)
    {
        char* const slash = strchr(at, '/');
        if (slash != NULL)
        {
            *slash = '\0';
        }
        const int next = openat(folder, at, O_RDONLY | O_NOFOLLOW | O_CLOEXEC | (slash != NULL ? O_DIRECTORY : O_NONBLOCK));
        if (slash == NULL)
        {
            file = next;
            ok = false;
        }
        else
        {
            if (folder != AT_FDCWD)
            {
                close(folder);
            }
            folder = next;
            ok = next >= 0;
            at = slash + 1;
        }
    }
    if (folder != AT_FDCWD && folder >= 0)
    {
        close(folder);
    }
    ok = file >= 0;
    FILE* const stream = file >= 0 ? fdopen(file, "r") : NULL;
    char line[BUSTER_NAMES_SETTINGS];
    size_t length = 0u;
    ok = ok && stream != NULL;
    bool first = ok;
    while (ok && first)
    {
        const int c = fgetc(stream);
        if (c == '\n' || c == EOF)
        {
            first = false;
        }
        else if (c == 0 || length + 1u >= sizeof(line))
        {
            ok = false;
        }
        else
        {
            line[length] = (char)c;
            length += 1u;
        }
    }
    if (stream != NULL)
    {
        ok = ok && !ferror(stream);
        fclose(stream);
    }
    else if (file >= 0)
    {
        close(file);
    }
    if (ok)
    {
        line[length] = '\0';
        ok = names_settings(line);
    }
    return ok;
}

static int names_compare(const void* left, const void* right)
{
    const char* const* const a = left;
    const char* const* const b = right;
    return strcmp(*a, *b);
}

static size_t names_lower(char* const* paths, size_t count, const char* key, size_t length)
{
    size_t low = 0u;
    size_t high = count;
    while (low < high)
    {
        const size_t middle = low + (high - low) / 2u;
        if (strncmp(paths[middle], key, length) < 0)
        {
            low = middle + 1u;
        }
        else
        {
            high = middle;
        }
    }
    return low;
}

static uint32_t names_raw_count(char* const* paths, size_t count, const char* prefix)
{
    const size_t length = strlen(prefix);
    uint32_t found = 0u;
    for (size_t i = names_lower(paths, count, prefix, length); i < count && strncmp(paths[i], prefix, length) == 0; i += 1u)
    {
        const char* const rest = paths[i] + length;
        const size_t tail = strlen(rest);
        if (strchr(rest, '/') == NULL && tail >= 4u && strcmp(rest + tail - 4u, ".raw") == 0)
        {
            found += 1u;
        }
    }
    return found;
}

int main(void)
{
    char** paths = NULL;
    size_t count = 0u;
    size_t capacity = 0u;
    char line[BUSTER_NAMES_PATH];
    bool clean = false;
    while (names_line(line, sizeof(line), &clean))
    {
        if (clean && names_wanted(line))
        {
            names_add(&paths, &count, &capacity, line);
        }
    }
    int status = ferror(stdin) ? 1 : 0;
    if (count > 1u)
    {
        qsort(paths, count, sizeof(*paths), names_compare);
    }
    size_t unique = 0u;
    for (size_t i = 0u; i < count; i += 1u)
    {
        if (unique == 0u || strcmp(paths[unique - 1u], paths[i]) != 0)
        {
            if (unique != i)
            {
                paths[unique] = paths[i];
            }
            unique += 1u;
        }
        else
        {
            free(paths[i]);
        }
    }
    count = unique;
    for (size_t i = 0u; i < count; i += 1u)
    {
        const char* const manifest = paths[i];
        const char* const slash = strrchr(manifest, '/');
        const char* const name = slash != NULL ? slash + 1 : manifest;
        if (strcmp(name, "manifest") == 0 && names_manifest_ok(manifest))
        {
            const size_t base = strlen(manifest) - strlen("manifest");
            char raw_path[BUSTER_NAMES_DERIVED];
            char results_path[BUSTER_NAMES_DERIVED];
            char log_path[BUSTER_NAMES_DERIVED];
            char results_log[BUSTER_NAMES_DERIVED];
            snprintf(raw_path, sizeof(raw_path), "%.*sraw/", (int)base, manifest);
            snprintf(results_path, sizeof(results_path), "%.*sresults/raw/", (int)base, manifest);
            snprintf(log_path, sizeof(log_path), "%.*srun.log", (int)base, manifest);
            snprintf(results_log, sizeof(results_log), "%.*sresults/run.log", (int)base, manifest);
            const uint32_t raw = names_raw_count(paths, count, raw_path);
            const uint32_t results = names_raw_count(paths, count, results_path);
            const size_t log_index = names_lower(paths, count, log_path, strlen(log_path));
            const size_t results_log_index = names_lower(paths, count, results_log, strlen(results_log));
            const bool has_log = log_index < count && strcmp(paths[log_index], log_path) == 0;
            const bool has_results_log = results_log_index < count && strcmp(paths[results_log_index], results_log) == 0;
            if (raw != 0u || has_log)
            {
                printf("%s\t%.*sraw\t%u\t%d\n", manifest, (int)base, manifest, (unsigned)raw, has_log ? 1 : 0);
            }
            if (results != 0u || has_results_log)
            {
                printf("%s\t%.*sresults/raw\t%u\t%d\n", manifest, (int)base, manifest, (unsigned)results, has_results_log ? 1 : 0);
            }
        }
    }
    if (fflush(stdout) != 0 || ferror(stdout))
    {
        status = 1;
    }
    for (size_t i = 0u; i < count; i += 1u)
    {
        free(paths[i]);
    }
    free(paths);
    return status;
}
