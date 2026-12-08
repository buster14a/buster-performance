#!/usr/bin/env python3
# faults.py TREE: plants one fault at a time in TREE's assembler (the patched tree), builds Develop under the lock and
# runs test-assembler; writes faults/status.txt: id, build status, test status, the test's last line. A fault keeps
# every variable used, so that -Werror builds it.
import subprocess, sys, os
tree = sys.argv[1]
W = "src/buster/compiler/assembler_words.c"
A = "src/buster/compiler/assembler.c"
faults = [
 ("far-is-near", W, "const __mmask8 far = valid & ~near;", "const __mmask8 far = valid & near;"),
 ("tail-short", W, "_bzhi_u32(0xffff, length - tail_first), source + tail_first)", "_bzhi_u32(0xffff, length - tail_first - (length != 0)), source + tail_first)"),
 ("kept-half", W, "_mm512_slli_epi64(sizes, 3)), _mm512_set1_epi64(1));", "_mm512_slli_epi64(sizes, 2)), _mm512_set1_epi64(1));"),
 ("kept-none", W, "asm_word_registers_vector(_mm512_and_si512(text, kept), sizes)", "asm_word_registers_vector(_mm512_or_si512(text, _mm512_and_si512(kept, _mm512_setzero_si512())), sizes)"),
 ("count-eight", W, "const uint32_t count = (uint32_t)_mm_popcnt_u32(valid);", "const uint32_t count = (uint32_t)_mm_popcnt_u32(valid | 0xff);"),
 ("place-zero", W, "parser->tokens[places[i]].reserved = cached[i];", "parser->tokens[places[i & 0]].reserved = cached[i];"),
 ("cached-zero", W, "parser->tokens[places[i]].reserved = cached[i];", "parser->tokens[places[i]].reserved = cached[i & 0];"),
 ("words-seven", W, "_mm256_cmple_epu32_mask(sizes, _mm256_set1_epi32(8));", "_mm256_cmple_epu32_mask(sizes, _mm256_set1_epi32(7));"),
 ("words-nine", W, "_mm256_cmple_epu32_mask(sizes, _mm256_set1_epi32(8));", "_mm256_cmple_epu32_mask(sizes, _mm256_set1_epi32(9));"),
 ("words-any-kind", W, "const __mmask8 words = _mm256_cmpeq_epi32_mask(kinds, _mm256_set1_epi32(BUSTER_ASM_WORD)) &", "const __mmask8 words = (_mm256_cmpeq_epi32_mask(kinds, _mm256_set1_epi32(BUSTER_ASM_WORD)) | 0xff) &"),
 ("move-starts", W, "_mm256_storeu_si256((__m256i*)starts, _mm256_loadu_si256((const __m256i*)(starts + 8)));", "_mm256_storeu_si256((__m256i*)starts, _mm256_loadu_si256((const __m256i*)(starts + 0)));"),
 ("move-lengths", W, "_mm256_storeu_si256((__m256i*)lengths, _mm256_loadu_si256((const __m256i*)(lengths + 8)));", "_mm256_storeu_si256((__m256i*)lengths, _mm256_loadu_si256((const __m256i*)(lengths + 0)));"),
 ("move-places", W, "_mm256_storeu_si256((__m256i*)places, _mm256_loadu_si256((const __m256i*)(places + 8)));", "_mm256_storeu_si256((__m256i*)places, _mm256_loadu_si256((const __m256i*)(places + 0)));"),
 ("queue-dropped", W, "            queued -= 8;", "            queued -= queued;"),
 ("last-whole", W, "(__mmask8)_bzhi_u32(0xff, queued), tail, tail_first);", "(__mmask8)_bzhi_u32(0xff, queued | 8), tail, tail_first);"),
 ("last-short", W, "(__mmask8)_bzhi_u32(0xff, queued), tail, tail_first);", "(__mmask8)_bzhi_u32(0xff, queued - 1), tail, tail_first);"),
 ("place-next", W, "_mm256_add_epi32(lanes, _mm256_set1_epi32((int)at))));", "_mm256_add_epi32(lanes, _mm256_set1_epi32((int)at + 1))));"),
 ("codes-cut", W, "_mm256_cvtusepi32_epi8(kinds));", "_mm256_cvtepi32_epi8(kinds));"),
 ("kinds-ends", W, "const __m256i kinds = _mm512_castsi512_si256(_mm512_permutex2var_epi32(first, _mm512_add_epi32(fields, _mm512_set1_epi32(2)), second));", "const __m256i kinds = _mm512_castsi512_si256(_mm512_permutex2var_epi32(first, _mm512_add_epi32(fields, _mm512_set1_epi32(1)), second));"),
 ("second-never", W, "const __m512i second = high != 0 ? _mm512_maskz_loadu_epi32(high, records + 4) : zero;", "const __m512i second = (high & 0) != 0 ? _mm512_maskz_loadu_epi32(high, records + 4) : zero;"),
 ("end-unmarked", W, "    parser->codes[parser->token_count] = '\\n';", "    parser->codes[parser->token_count] = ' ';"),
 ("brace-unopened", W, " | _mm512_cmpeq_epi8_mask(codes, _mm512_set1_epi8('{'));", " | (_mm512_cmpeq_epi8_mask(codes, _mm512_set1_epi8('{')) & 0);"),
 ("bracket-unclosed", W, " | _mm512_cmpeq_epi8_mask(codes, _mm512_set1_epi8(']')) |", " | (_mm512_cmpeq_epi8_mask(codes, _mm512_set1_epi8(']')) & 0) |"),
 ("paren-unopened", W, "const uint64_t opened = _mm512_cmpeq_epi8_mask(codes, _mm512_set1_epi8('(')) |", "const uint64_t opened = (_mm512_cmpeq_epi8_mask(codes, _mm512_set1_epi8('(')) & 0) |"),
 ("sum-1", W, "__m512i sums = _mm512_add_epi8(steps, asm_bytes_up(steps, lanes, 1));", "__m512i sums = _mm512_add_epi8(steps, _mm512_and_si512(asm_bytes_up(steps, lanes, 1), _mm512_setzero_si512()));"),
 ("sum-2", W, "sums = _mm512_add_epi8(sums, asm_bytes_up(sums, lanes, 2));", "sums = _mm512_add_epi8(sums, asm_bytes_up(sums, lanes, 3));"),
 ("sum-8", W, "sums = _mm512_add_epi8(sums, asm_bytes_up(sums, lanes, 8));", "sums = _mm512_add_epi8(sums, _mm512_and_si512(asm_bytes_up(sums, lanes, 8), _mm512_setzero_si512()));"),
 ("sum-32", W, "sums = _mm512_add_epi8(sums, asm_bytes_up(sums, lanes, 32));", "sums = _mm512_add_epi8(sums, _mm512_and_si512(asm_bytes_up(sums, lanes, 32), _mm512_setzero_si512()));"),
 ("shallow-3", W, "const uint64_t shallow = 0 - (uint64_t)(depth <= 64);", "const uint64_t shallow = 0 - (uint64_t)(depth <= 3);"),
 ("shallow-always", W, "const uint64_t shallow = 0 - (uint64_t)(depth <= 64);", "const uint64_t shallow = 0 - (uint64_t)((depth <= 64) | (depth > 64));"),
 ("carry-ignored", W, "_mm512_set1_epi8((char)(0 - depth))) & shallow;", "_mm512_set1_epi8((char)(0 - (depth & 0)))) & shallow;"),
 ("before-is-after", W, "_mm512_cmpeq_epi8_mask(_mm512_sub_epi8(sums, steps),", "_mm512_cmpeq_epi8_mask(_mm512_sub_epi8(sums, _mm512_and_si512(steps, _mm512_setzero_si512())),"),
 ("no-unmatched", W, "const uint64_t failing = rest & ((closed & zero) | (line & ~zero));", "const uint64_t failing = rest & ((closed & zero & 0) | (line & ~zero));"),
 ("no-unclosed", W, "const uint64_t failing = rest & ((closed & zero) | (line & ~zero));", "const uint64_t failing = rest & ((closed & zero) | (line & ~zero & 0));"),
 ("no-restart", W, "const uint64_t through = _blsmsk_u64(failing);", "const uint64_t through = _blsmsk_u64(failing & 0);"),
 ("commas-any-depth", W, "commas |= comma & zero & rest & through;", "commas |= comma & (zero | ~0ull) & rest & through;"),
 ("commas-past-fault", W, "commas |= comma & zero & rest & through;", "commas |= comma & zero & rest & (through | ~0ull);"),
 ("faults-all", W, "faults |= _blsi_u64(failing);", "faults |= failing;"),
 ("depth-kept", W, "depth = failing != 0 ? 0 : after;", "depth = (failing & 0) != 0 ? 0 : after;"),
 ("after-whole-block", W, "(uint32_t)_mm_popcnt_u64(opened & rest) - (uint32_t)_mm_popcnt_u64(closed & rest);", "(uint32_t)_mm_popcnt_u64(opened & (rest | valid)) - (uint32_t)_mm_popcnt_u64(closed & rest);"),
 ("rest-emptied", W, "            rest &= ~through;", "            rest &= ~through & 0;"),
 ("capacity-short", W, "    parser->instruction_capacity = lines;", "    parser->instruction_capacity = lines - 1;"),
 ("valid-whole", W, "const uint64_t valid = left >= 64 ? ~0ull : _bzhi_u64(~0ull, left);", "const uint64_t valid = left >= 64 ? ~0ull : _bzhi_u64(~0ull, left | 64);"),
 ("mark-before-from", A, "uint64_t left = bits[word] & (~0ull << (from & 63));", "uint64_t left = bits[word] & (~0ull << (from & 0));"),
 ("mark-past-limit", A, "result = found < limit ? (uint32_t)found : limit;", "result = found < limit || found < 64 * (uint64_t)(last + 1) ? (uint32_t)found : limit;"),
 ("mark-one-word", A, "while (left == 0 && word < last)", "while (left == 0 && word < (last & 0))"),
 ("limit-end", A, "const uint32_t limit = fault < end ? fault : end;", "const uint32_t limit = fault < end && fault == 0 ? fault : end;"),
 ("fault-search-short", A, "const uint32_t fault = asm_next_mark(parser->fault_bits, first, end + 1);", "const uint32_t fault = asm_next_mark(parser->fault_bits, first, end) == end ? end + 1 : asm_next_mark(parser->fault_bits, first, end);"),
 ("operand-at-fault", A, "if (i < limit || limit == end)", "if (i < limit || limit == end || i == limit)"),
 ("no-operand-at-end", A, "if (i < limit || limit == end)", "if (i < limit)"),
 ("unmatched-unreported", A, "        if (fault < end)\n        {\n            asm_fail(parser, parser->tokens[fault].start, \"unmatched operand delimiter\");", "        if (fault < end && fault == 0)\n        {\n            asm_fail(parser, parser->tokens[fault].start, \"unmatched operand delimiter\");"),
 ("unclosed-unreported", A, "        else if (fault == end)\n        {\n            asm_fail(parser, location, \"unclosed operand delimiter\");", "        else if (fault == end && fault == 0)\n        {\n            asm_fail(parser, location, \"unclosed operand delimiter\");"),
 ("unmatched-at-instruction", A, "asm_fail(parser, parser->tokens[fault].start, \"unmatched operand delimiter\");", "asm_fail(parser, parser->tokens[fault & 0].start + location, \"unmatched operand delimiter\");"),
 ("statement-end-next", A, "uint32_t end = asm_next_mark(parser->line_bits, parser->at, parser->token_count);", "uint32_t end = asm_next_mark(parser->line_bits, parser->at + 1, parser->token_count);"),
 ("prefix-end-stale", A, "end = asm_next_mark(parser->line_bits, next, parser->token_count);", "end = asm_next_mark(parser->line_bits, next - 1, parser->token_count);"),
 ("first-not-advanced", A, "            first = i + 1;\n        }\n        if (fault < end)", "            first = i + (i == limit);\n        }\n        if (fault < end)"),
]
env = dict(os.environ, EXCLUSIVE_OWNER="claude-epic-3452", EXCLUSIVE_TITLE="Phase C/D scalar-route work #2924", EXCLUSIVE_LINK="https://github.com/buster14a/buster/issues/3452")
lock = os.path.expanduser("~/buster-fast-bench/exclusive.sh")
out = os.environ.get("FAULTS_DIR", "faults")
os.makedirs(out, exist_ok=True)
pristine = {f: open(os.path.join(tree, f)).read() for f in (W, A)}
only = sys.argv[2:] 
with open(out + "/status.txt", "a") as status:
    for name, path, old, new in faults:
        if only and name not in only:
            continue
        text = pristine[path]
        if text.count(old) != 1:
            status.write("%s: the text occurs %d times\n" % (name, text.count(old))); status.flush(); continue
        open(os.path.join(tree, path), "w").write(text.replace(old, new))
        build = subprocess.run([lock, "timeout", "-k", "5", "560", "./build.sh"], cwd=tree, env=env, stdout=open(out + "/%s-build.log" % name, "w"), stderr=subprocess.STDOUT)
        line = "build failed"
        code = -1
        if build.returncode == 0:
            test = subprocess.run([lock, "timeout", "-k", "5", "300", "./build/compiler", "test-assembler"], cwd=tree, env=env, stdout=open(out + "/%s-test.log" % name, "w"), stderr=subprocess.STDOUT)
            code = test.returncode
            lines = [l for l in open(out + "/%s-test.log" % name, errors="replace").read().strip().split("\n") if l.startswith("assembler:")]
            line = lines[-1] if lines else "no summary line"
        status.write("%s: build %d, test %d: %s\n" % (name, build.returncode, code, line)); status.flush()
        open(os.path.join(tree, path), "w").write(text)
    status.write("done\n")
