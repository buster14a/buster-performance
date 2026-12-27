/* audit.c: independent correctness receipt checker for the offline prototype. */
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define BUSTER_AUDIT_LINE_BYTES 128
#define BUSTER_AUDIT_MAX_REASON 40

static bool read_line(FILE *stream, char *line, const char **error)
{
    size_t used = 0;
    bool bad_nul = false;
    bool too_long = false;
    int ch = fgetc(stream);
    while (ch != EOF && ch != '\n')
    {
        bad_nul = bad_nul || ch == 0;
        too_long = too_long || used == BUSTER_AUDIT_LINE_BYTES - 1;
        if (used < BUSTER_AUDIT_LINE_BYTES - 1)
        {
            line[used++] = (char)ch;
        }
        ch = fgetc(stream);
    }
    line[used] = '\0';
    *error = bad_nul ? "embedded NUL" : too_long ? "line too long"
        : ch == EOF && ferror(stream) ? "read error"
        : ch == EOF && used != 0 ? "missing LF" : NULL;
    return ch == '\n' && *error == NULL;
}

static bool parse_u32(const char *text, size_t length, uint32_t *value)
{
    bool valid = length > 0 && (length == 1 || text[0] != '0');
    uint64_t accumulator = 0;
    for (size_t i = 0; valid && i < length; ++i)
    {
        const unsigned char ch = (unsigned char)text[i];
        if (ch < '0' || ch > '9' || accumulator > (UINT32_MAX - (uint64_t)(ch - '0')) / 10)
        {
            valid = false;
            continue;
        }
        accumulator = accumulator * 10 + (uint64_t)(ch - '0');
    }
    *value = (uint32_t)accumulator;
    return valid;
}

static bool valid_skip_reason(const char *reason)
{
    const size_t length = strlen(reason);
    bool valid = length >= 1 && length <= BUSTER_AUDIT_MAX_REASON;
    for (size_t i = 0; valid && i < length; ++i)
    {
        const char ch = reason[i];
        valid = i == 0 ? (ch >= 'a' && ch <= 'z')
            : (ch >= 'a' && ch <= 'z') || (ch >= '0' && ch <= '9') || ch == '-';
    }
    return valid && !(length == 2 && reason[0] == 'o' && reason[1] == 'k');
}

int main(int argc, char **argv)
{
    int result = 1;
    if (argc != 3)
    {
        fprintf(stderr, "usage: %s REFERENCE.tsv ACTUAL.tsv\n", argv[0]);
    }
    else
    {
        FILE *reference = fopen(argv[1], "rb");
        FILE *actual = fopen(argv[2], "rb");
        if (reference == NULL || actual == NULL)
        {
            fprintf(stderr, "audit: cannot open %s\n", reference == NULL ? argv[1] : argv[2]);
        }
        else
        {
            size_t total = 0;
            size_t answered = 0;
            size_t skipped = 0;
            size_t row = 1;
            const char *fail_side = "audit";
            const char *fail_reason = NULL;
            for (;;)
            {
                char ref_line[BUSTER_AUDIT_LINE_BYTES];
                char act_line[BUSTER_AUDIT_LINE_BYTES];
                const char *ref_error = NULL;
                const char *act_error = NULL;
                const bool ref_row = read_line(reference, ref_line, &ref_error);
                const bool act_row = read_line(actual, act_line, &act_error);
                if (ref_error != NULL || act_error != NULL || ref_row != act_row)
                {
                    fail_side = ref_error != NULL ? "reference" : act_error != NULL ? "actual" : ref_row ? "reference" : "actual";
                    fail_reason = ref_error != NULL ? ref_error : act_error != NULL ? act_error : "extra row";
                    break;
                }
                if (!ref_row)
                {
                    break;
                }
                const char *ref_tab = strchr(ref_line, '\t');
                const char *act_tab = strchr(act_line, '\t');
                const char *act_tab2 = act_tab == NULL ? NULL : strchr(act_tab + 1, '\t');
                uint32_t ref_call = 0;
                uint32_t ref_decl = 0;
                uint32_t act_call = 0;
                uint32_t act_decl = 0;
                const bool ref_ok = ref_tab != NULL && parse_u32(ref_line, (size_t)(ref_tab - ref_line), &ref_call)
                    && parse_u32(ref_tab + 1, strlen(ref_tab + 1), &ref_decl) && ref_decl != 0;
                const bool act_ok = act_tab != NULL && act_tab2 != NULL && parse_u32(act_line, (size_t)(act_tab - act_line), &act_call)
                    && parse_u32(act_tab + 1, (size_t)(act_tab2 - act_tab - 1), &act_decl);
                const bool ids_ok = ref_ok && act_ok && (size_t)ref_call == total + 1 && act_call == ref_call;
                const bool reason_ok = act_ok && (act_decl == 0 ? valid_skip_reason(act_tab2 + 1) : strcmp(act_tab2 + 1, "ok") == 0);
                if (!(ids_ok && reason_ok && (act_decl == 0 || act_decl == ref_decl)))
                {
                    fail_side = !ref_ok || (act_ok && (size_t)ref_call != total + 1) ? "reference" : "actual";
                    fail_reason = !ref_ok ? "malformed reference row" : !act_ok ? "malformed actual row"
                        : (size_t)ref_call != total + 1 ? "call id is not next" : act_call != ref_call ? "call id mismatch"
                        : act_decl == 0 ? "invalid unsupported reason"
                        : strcmp(act_tab2 + 1, "ok") != 0 ? "answered reason is not ok" : "chosen declaration mismatch";
                    break;
                }
                skipped += act_decl == 0;
                answered += act_decl != 0;
                ++total;
                ++row;
            }
            if (fail_reason == NULL && answered == 0)
            {
                row = total == 0 ? 1 : total;
                fail_side = "receipt";
                fail_reason = "no answered calls";
            }
            if (fail_reason != NULL)
            {
                fprintf(stderr, "audit: %s row %zu: %s\n", fail_side, row, fail_reason);
            }
            else
            {
                printf("total=%zu answered=%zu skipped=%zu\n", total, answered, skipped);
                result = 0;
            }
        }
        if (reference)
        {
            fclose(reference);
        }
        if (actual)
        {
            fclose(actual);
        }
    }
    return result;
}
