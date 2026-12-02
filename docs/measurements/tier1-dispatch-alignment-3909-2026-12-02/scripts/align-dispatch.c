// Place candidate dispatch spans in the retained assembly emitted by Buster -S.
// Assemble the marked baseline first and give the measured spans to the aligned pass.
#define _POSIX_C_SOURCE 200809L
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { history_length = 10, max_spans = 256 };

typedef struct SourceLine
{
    char* text;
    char* operation;
    char* operand;
} SourceLine;

typedef struct DispatchSpan
{
    size_t before;
    size_t jump;
    unsigned bytes;
} DispatchSpan;

static bool instruction_is(const SourceLine* line, const char* mnemonic)
{
    size_t length = strlen(mnemonic);
    return line->operation != NULL && (size_t)(line->operand - line->operation) > length &&
           strncmp(line->operation, mnemonic, length) == 0 &&
           (line->operation[length] == ' ' || line->operation[length] == '\t');
}

static bool instruction_width(const SourceLine* line, const char* mnemonic, const char* explicit_width)
{
    return instruction_is(line, mnemonic) || instruction_is(line, explicit_width);
}

static bool immediate_is(const SourceLine* line, long immediate)
{
    char* end = NULL;
    return line->operand[0] == '$' && strtol(line->operand + 1, &end, 0) == immediate && *end == ',';
}

static bool indirect_jump(const SourceLine* line)
{
    return (instruction_is(line, "jmp") || instruction_is(line, "jmpq")) && line->operand[0] == '*';
}

static bool sqlite_dispatch(const SourceLine* lines, const size_t records[history_length])
{
    const SourceLine* predecessor = lines + records[0];
    const SourceLine* latch = lines + records[1];
    const SourceLine* step = lines + records[2];
    const SourceLine* opcode = lines + records[3];
    const SourceLine* bound = lines + records[4];
    return (instruction_is(predecessor, "jmp") || instruction_is(predecessor, "jmpq")) && predecessor->operand[0] != '*' &&
           instruction_width(latch, "add", "addq") && immediate_is(latch, 24) && instruction_width(step, "add", "addq") && immediate_is(step, 1) &&
           instruction_is(opcode, "movzbl") && instruction_width(bound, "cmp", "cmpl") && immediate_is(bound, 186) &&
           instruction_is(lines + records[5], "ja") && instruction_width(lines + records[6], "lea", "leaq") &&
           instruction_is(lines + records[7], "movslq") && instruction_width(lines + records[8], "add", "addq");
}

// Fetch the opcode, advance the PC, mask the opcode and load its target.
// Some handlers keep the table address across blocks or restore registers
// between the table load and the indirect jump.
static size_t lua_dispatch_first(const SourceLine* lines, const size_t records[history_length])
{
    const unsigned jump = history_length - 1;
    unsigned opcode = jump - 1;
    while (opcode > 3 && !(instruction_width(lines + records[opcode], "and", "andl") &&
                            immediate_is(lines + records[opcode], 127)))
    {
        opcode -= 1;
    }
    const SourceLine* load = lines + records[opcode - 3];
    const SourceLine* advance = lines + records[opcode - 2];
    const SourceLine* move = lines + records[opcode - 1];
    unsigned table_index = opcode + 1;
    const SourceLine* table = lines + records[table_index];
    if (instruction_width(table, "lea", "leaq") && strstr(table->operand, "luaV_execute.disptab(%rip)") != NULL)
    {
        table_index += 1;
        table = lines + records[table_index];
    }
    bool restores = true;
    for (unsigned r = table_index + 1; r < jump; r += 1)
    {
        restores &= instruction_width(lines + records[r], "mov", "movq");
    }
    const bool pc_advanced = (instruction_width(advance, "add", "addq") && immediate_is(advance, 4)) ||
                             (instruction_width(advance, "lea", "leaq") && strncmp(advance->operand, "4(", 2) == 0);
    const bool valid = opcode > 3 && table_index < jump && jump - table_index <= 3 && restores &&
                       instruction_width(load, "mov", "movl") && load->operand[0] == '(' && pc_advanced &&
                       instruction_width(move, "mov", "movl") && instruction_width(table, "mov", "movq") &&
                       strstr(table->operand, ",8)") != NULL;
    return valid ? records[opcode - 3] : 0;
}

static bool local_label(const char* line)
{
    return line[0] == '.' && line[1] == 'L' && strchr(line, ':') != NULL;
}

// The taken edge in the no-tracing path must enter after the padding. Other
// paths may fall through the NOPs only when returning from the tracing code.
static bool skips_padding(const SourceLine* lines, size_t before, size_t first)
{
    bool found = false;
    bool trace = false;
    const size_t earliest = before > 24 ? before - 24 : 0;
    for (size_t i = before; i > earliest && !found;)
    {
        i -= 1;
        if ((instruction_is(lines + i, "call") || instruction_is(lines + i, "callq")) &&
            strstr(lines[i].operand, "luaG_traceexec") != NULL)
        {
            trace = true;
        }
        if (trace && (instruction_is(lines + i, "je") || instruction_is(lines + i, "jz") ||
                      instruction_is(lines + i, "jmp")))
        {
            size_t operand_length = strcspn(lines[i].operand, " \t\r\n");
            for (size_t label = before; label < first; label += 1)
            {
                const char* anchor = lines[label].text;
                found |= local_label(anchor) && strcspn(anchor, ":") == operand_length &&
                         strncmp(anchor, lines[i].operand, operand_length) == 0;
            }
        }
    }
    return found;
}

static SourceLine parse_line(char* text)
{
    SourceLine line = { .text = text };
    if (text[0] == '\t')
    {
        char* at = text + strspn(text, " \t");
        while (*at == '{')
        {
            char* next = strchr(at, '}');
            at = next != NULL ? next + 1 : at + strlen(at);
            at += strspn(at, " \t");
        }
        if (*at >= 'a' && *at <= 'z')
        {
            line.operation = at;
            at += strcspn(at, " \t\r\n");
            line.operand = at + strspn(at, " \t");
        }
        else if (strncmp(at, ".byte ", 6) == 0)
        {
            // Escaped instructions still occupy a slot in the instruction history.
            line.operation = at;
            line.operand = at + 6;
        }
    }
    return line;
}

int main(int argc, char** argv)
{
    bool valid = argc == 2 || argc == 3;
    const bool lua = valid && strcmp(argv[1], "lua") == 0;
    valid = valid && (lua || strcmp(argv[1], "st") == 0);
    const char* function = lua ? "luaV_execute" : "sqlite3VdbeExec";
    const bool align = argc == 3;
    FILE* sizes = valid && align ? fopen(argv[2], "r") : NULL;
    valid = valid && (!align || sizes != NULL);
    SourceLine* lines = NULL;
    size_t count = 0;
    size_t capacity = 0;
    size_t entry = 0;
    size_t end = 0;
    char entry_text[64];
    char size_directive[64];
    snprintf(entry_text, sizeof(entry_text), "%s:\n", function);
    snprintf(size_directive, sizeof(size_directive), "\t.size %s,", function);

    DispatchSpan spans[max_spans];
    unsigned span_count = 0;
    unsigned indirect_jumps = 0;
    bool inside = false;
    size_t recent[history_length] = { 0 };
    unsigned records = 0;
    char* buffer = NULL;
    size_t buffer_capacity = 0;
    while (valid && getline(&buffer, &buffer_capacity, stdin) >= 0)
    {
        if (count == capacity)
        {
            size_t new_capacity = capacity != 0 ? capacity * 2 : 4096;
            SourceLine* grown = realloc(lines, new_capacity * sizeof(*lines));
            if (grown == NULL)
            {
                valid = false;
                break;
            }
            lines = grown;
            capacity = new_capacity;
        }
        char* text = strdup(buffer);
        if (text == NULL)
        {
            valid = false;
            break;
        }
        lines[count] = parse_line(text);
        if (strcmp(text, entry_text) == 0)
        {
            valid = !inside && entry == 0 && count != 0;
            inside = true;
            entry = count;
        }
        if (strncmp(text, size_directive, strlen(size_directive)) == 0)
        {
            valid = inside && end == 0;
            inside = false;
            end = count;
        }
        if (inside && lines[count].operation != NULL)
        {
            memmove(recent, recent + 1, (history_length - 1) * sizeof(*recent));
            recent[history_length - 1] = count;
            records += 1;
            if (records >= history_length && indirect_jump(lines + count))
            {
                indirect_jumps += 1;
                size_t first = lua ? lua_dispatch_first(lines, recent) : sqlite_dispatch(lines, recent) ? recent[1] : 0;
                if (lua && first > entry + 2 && local_label(lines[first - 2].text) &&
                    instruction_width(lines + first - 1, "mov", "movq") && strstr(lines[first - 1].operand, "(%rsp)") != NULL)
                {
                    // A fast-path entry that writes a saved register before fetching the opcode.
                    first -= 1;
                }
                if (first != 0)
                {
                    size_t before = first;
                    while (before > entry + 1 && local_label(lines[before - 1].text))
                    {
                        before -= 1;
                    }
                    if (before == first || (lua && !skips_padding(lines, before, first)))
                    {
                        fprintf(stderr, "Skipping dispatch at source line %zu without a branch past the gap\n", first + 1);
                    }
                    else if (span_count < max_spans)
                    {
                        spans[span_count++] = (DispatchSpan){ .before = before, .jump = count };
                    }
                    else
                    {
                        valid = false;
                    }
                }
            }
        }
        count += 1;
    }
    valid = valid && !ferror(stdin) && entry != 0 && !inside && (lua ? span_count != 0 && span_count == indirect_jumps : span_count == 1);
    fprintf(stderr, "%s: %u marked spans, %u indirect jumps\n", function, span_count, indirect_jumps);
    for (unsigned span = 0; valid && align && span < span_count; span += 1)
    {
        unsigned id = 0;
        unsigned bytes = 0;
        valid = fscanf(sizes, "%u%u", &id, &bytes) == 2 && id == span + 1 && bytes > 1 && bytes <= 64;
        spans[span].bytes = bytes;
    }
    if (valid && align)
    {
        unsigned extra;
        valid = fscanf(sizes, "%u", &extra) == EOF && !ferror(sizes);
    }
    unsigned span = 0;
    for (size_t line = 0; valid && line < count; line += 1)
    {
        if (align && line == entry)
        {
            fputs("\t.p2align 6, 0xcc\n", stdout);
        }
        if (span < span_count && line == spans[span].before)
        {
            if (align)
            {
                printf("\t.p2align 6,,%u\n", spans[span].bytes - 1);
            }
            printf("buster3909_begin_%u:\n", span + 1);
            fprintf(stderr, "%u\t%zu\t%zu\n", span + 1, line + 1, spans[span].jump + 1);
        }
        if (align && line == end)
        {
            printf("\t.size %s, .-%s\n", function, function);
        }
        else
        {
            fputs(lines[line].text, stdout);
        }
        if (span < span_count && line == spans[span].jump)
        {
            printf("buster3909_end_%u:\n", span + 1);
            span += 1;
        }
    }
    valid = valid && fflush(stdout) == 0 && span == span_count;
    if (!valid)
    {
        fputs("Usage: align-dispatch st|lua [ID_AND_BYTE_LENGTHS] < original.s > marked.s\n", stderr);
    }
    if (sizes != NULL)
    {
        fclose(sizes);
    }
    for (size_t line = 0; line < count; line += 1)
    {
        free(lines[line].text);
    }
    free(lines);
    free(buffer);
    return valid ? EXIT_SUCCESS : EXIT_FAILURE;
}
