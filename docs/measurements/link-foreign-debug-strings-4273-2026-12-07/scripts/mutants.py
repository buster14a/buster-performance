#!/usr/bin/env python3
# mutants.py PATCH [NAME...]: in the base tree with patches/PATCH applied, each mutant of the list (or the named ones):
# its text replaced, a Develop build and `test-foreign --cross-check` under the 9700X lock, a hold each; the mutant is
# killed if the build or the test fails. Results in results/mutants-PATCH.txt; the tree is put back.
import os, subprocess, sys, time
D = os.path.expanduser('~/buster-fast-bench/4273-opencode')
S = 'src/buster/compiler/foreign_debug_strings.c'
X = 'src/buster/compiler/executable_impl.c'
F = 'src/buster/compiler/foreign_debug.c'
MUTANTS = [
    ('keeps-largest-occurrence', S, 'while (me < word && !won)', 'while (me > word && !won)'),
    ('first-start-from-stale-carry', S, 'uint64_t carry = lane->word == 0 ? 1 : lane->carry;', 'uint64_t carry = lane->carry;'),
    ('no-carry-between-words', S, 'carry = nuls >> 63;', 'carry = 0;'),
    ('nine-starts-in-a-word', S, 'if (count > 8)', 'if (count > 9)'),
    ('last-string-not-inserted', S, 'terminated ? lane->found : lane->found - 1;', 'lane->found - 1;'),
    ('last-string-ends-at-garbage', S, 'lane->done + count < lane->found ? (uint32_t)(section->found[lane->done + count] >> 32) : (uint32_t)size;', '(uint32_t)(section->found[lane->done + count] >> 32);'),
    ('index-without-its-end', S, 'section->index[(words + 1) / 2] = lane->found;', ''),
    ('index-written-every-word', S, 'if ((w & 1) == 0)\n                    {', 'if ((w & 1) == 0 || true)\n                    {'),
    ('slots-not-moved', S, 'foreign_debug_string_move(pool, section->found, s < mine.section ? section->count : mine.done);', 'foreign_debug_string_move(pool, section->found, 0);'),
    ('current-section-slots-not-moved', S, 's < mine.section ? section->count : mine.done);', 'section->count);'),
    ('moved-slot-drops-start', S, '_mm512_or_si512(_mm512_andnot_si512(low, old), _mm512_cvtepu32_epi64(moved))', '_mm512_cvtepu32_epi64(moved)'),
    ('every-candidate-kept', S, 'if ((word & BUSTER_FOREIGN_DEBUG_STRING_OCCURRENCE_MASK) == ((uint64_t)candidate.section << 32 | candidate.start))', 'if (word != 0)'),
    ('place-without-start', S, '_mm512_or_si512(_mm512_andnot_si512(low, found), _mm512_cvtepu32_epi64(places))', '_mm512_cvtepu32_epi64(places)'),
    ('unterminated-taken', S, 'if (!terminated)\n                {\n                    foreign_debug_string_lane_fail(pool, index, false);\n                }', ''),
    ('limit-ignored', S, 'const bool fits = bytes <= pool->limit;', 'const bool fits = true;'),
    ('kept-base-not-reset', S, 'at = candidate.section != current ? section->kept_base : at;', 'at = current == UINT32_MAX ? section->kept_base : at;'),
    ('block-without-base', S, '(uint32_t)(pool->base + at);', '(uint32_t)at;'),
    ('grown-table-keeps-old-slot', S, 'uint64_t slot = hash & (capacity - 1);\n                while', 'uint64_t slot = old;\n                while'),
    ('budget-of-grown-table-forgets-inserted', S, 'pool->budget = capacity / 2 - pool->inserted;', 'pool->budget = capacity / 2;'),
    ('tag-not-compared', S, 'word >> BUSTER_FOREIGN_DEBUG_STRING_TAG_SHIFT == me >> BUSTER_FOREIGN_DEBUG_STRING_TAG_SHIFT && foreign_debug_string_same', 'foreign_debug_string_same'),
    ('bytes-not-compared', S, ' && foreign_debug_string_same(pool, bytes + starts[k], length, word))', ' && (foreign_debug_string_same(pool, bytes + starts[k], length, word) || length < UINT64_MAX))'),
    ('compare-stops-at-64', S, 'for (uint64_t at = 0; result && at <= length; at += 64)\n    {\n        const uint64_t left = length + 1 - at;', 'for (uint64_t at = 0; result && at < 64 && at <= length; at += 64)\n    {\n        const uint64_t left = length + 1 - at;'),
    ('end-of-section-refused-by-writer', X, 'bool result = strings->size != 0 && at <= strings->size;', 'bool result = strings->size != 0 && at < strings->size;'),
    ('string-before-its-start', X, 'while (ordinal < end && strings->strings[ordinal] >> 32 <= byte)', 'while (ordinal < end && strings->strings[ordinal] >> 32 < byte)'),
    ('exact-own-addend-dropped', X, 'value += own ? (uint64_t)relocation.r_addend : 0;', ''),
    ('exact-own-addend-in-place', X, 'const uint64_t at = (held & UINT32_MAX) + (own ? 0 : (uint64_t)relocation.r_addend);', 'const uint64_t at = (held & UINT32_MAX) + (uint64_t)relocation.r_addend;'),
    ('vector-own-addend-dropped', X, 'written = _mm512_mask_add_epi64(written, started & own, written, addends);', ''),
    ('vector-own-addend-in-place', X, 'const __m512i at = _mm512_mask_add_epi64(symbol_place, (__mmask8)~own, symbol_place, addends);', 'const __m512i at = _mm512_add_epi64(symbol_place, addends);'),
    ('vector-start-not-verified', X, 'started = _mm512_mask_cmpeq_epi64_mask(among, _mm512_srli_epi64(string, 32), at);', 'started = among;'),
    ('vector-place-with-start', X, 'written = _mm512_mask_and_epi64(written, started, string, low32);', 'written = _mm512_mask_mov_epi64(written, started, string);'),
    ('vector-other-map-taken', X, 'const __mmask8 mapped = _mm512_mask_cmpeq_epi64_mask(stringed, map, _mm512_set1_epi64((long long)first_map));', 'const __mmask8 mapped = stringed;'),
    ('vector-unfit-string-taken', X, 'const __mmask8 valued = (__mmask8)~named | placed | addressed | started;', 'const __mmask8 valued = (__mmask8)~named | placed | addressed;'),
    ('check-end-of-section-refused', F, 'const bool outside = stringed && (symbol.st_value > UINT32_MAX || string_place > string_bytes);', 'const bool outside = stringed && (symbol.st_value > UINT32_MAX || string_place >= string_bytes);'),
    ('check-own-addend-in-place', F, 'const uint64_t string_place = symbol.st_value + (ELF64_ST_TYPE(symbol.st_info) == STT_SECTION ? (uint64_t)relocation.r_addend : 0);', 'const uint64_t string_place = symbol.st_value + (uint64_t)relocation.r_addend;'),
    ('check-outside-taken', F, 'if (!fits || wide || outside || (sectioned && module_offset))', 'if (!fits || wide || (outside && string_bytes == UINT64_MAX) || (sectioned && module_offset))'),
    ('vector-check-outside-taken', F, 'pass = same == stringed && inside_string == stringed && (stringed & module) == 0;', 'pass = same == stringed && (inside_string | stringed) == stringed && (stringed & module) == 0;'),
    ('section-symbol-as-own', F, "const uint64_t own = ELF64_ST_TYPE(symbol.st_info) != STT_SECTION ? BUSTER_EXECUTABLE_DEBUG_STRING_OWN : 0;", "const uint64_t own = BUSTER_EXECUTABLE_DEBUG_STRING_OWN;"),
    ('own-symbol-as-section', F, "const uint64_t own = ELF64_ST_TYPE(symbol.st_info) != STT_SECTION ? BUSTER_EXECUTABLE_DEBUG_STRING_OWN : 0;", "const uint64_t own = 0;"),
    ('lone-section-merged', F, 'if (string_counts[kind] == 1)', 'if (string_counts[kind] == UINT32_MAX)'),
    ('lone-section-at-zero', F, 'plan->bases[id][section] = lone_base[kind];', 'plan->bases[id][section] = 0;'),
    ('lone-part-at-zero', F, '.offset = lone_base[kind], .size = size, .bytes = bytes, .owner = id', '.offset = 0, .size = size, .bytes = bytes, .owner = id'),
    ('lone-size-not-counted', F, 'plan->sizes[kind] = lone_base[kind] + string_bytes[kind] < 0xfffffff0u ? lone_base[kind] + string_bytes[kind] : 0xfffffff0u;', ''),
    ('relocated-strings-merged', F, 'merge && size != 0 && size < 0xfffffff0u && relocated[section] == 0 &&', 'merge && size != 0 && size < 0xfffffff0u &&'),
    ('aligned-strings-merged', F, 'header->sh_entsize == 1 && alignment == 1;', 'header->sh_entsize == 1;'),
    ('wide-strings-merged', F, '(SHF_MERGE | SHF_STRINGS) && header->sh_entsize == 1', '(SHF_MERGE | SHF_STRINGS)'),
    ('unflagged-strings-merged', F, 'return (header->sh_flags & (SHF_MERGE | SHF_STRINGS)) == (SHF_MERGE | SHF_STRINGS) &&', 'return'),
    ('merged-part-without-base', F, '.offset = pool->base, .size = pool->merged_bytes, .bytes = pool->merged', '.offset = 0, .size = pool->merged_bytes, .bytes = pool->merged'),
]
def run(command, log, title):
    env = dict(os.environ, EXCLUSIVE_OWNER='4273-opencode', EXCLUSIVE_TITLE='buster#4273 debug strings: ' + title, EXCLUSIVE_LINK='https://github.com/buster14a/buster/issues/4273', TMPDIR=D + '/tmp')
    with open(log, 'w') as out:
        return subprocess.run([os.path.expanduser('~/buster-fast-bench/exclusive.sh'), 'timeout', '-k', '15', '600'] + command, cwd=D + '/base', stdout=out, stderr=subprocess.STDOUT, env=env).returncode
def main():
    patch = sys.argv[1]
    wanted = sys.argv[2:]
    base = D + '/base'
    os.makedirs(D + '/tmp', exist_ok=True)
    subprocess.run('git checkout -q . && git clean -q -fd src docs && git apply --whitespace=nowarn ../patches/' + patch, shell=True, cwd=base, check=True)
    results = D + '/results/mutants-' + patch.replace('.patch', '') + '.txt'
    with open(results, 'a') as out:
        for name, path, old, new in MUTANTS:
            if wanted and name not in wanted:
                continue
            original = open(base + '/' + path).read()
            if original.count(old) != 1:
                out.write('%s\tNOT APPLIED (%d matches)\n' % (name, original.count(old))); out.flush()
                continue
            open(base + '/' + path, 'w').write(original.replace(old, new))
            started = time.time()
            built = run(['./build.sh'], D + '/results/mutant.build.log', 'mutant ' + name)
            tested = run(['./build/compiler', 'test-foreign', '--cross-check'], D + '/results/mutant.test.log', 'mutant ' + name) if built == 0 else -1
            failures = subprocess.run("grep -h 'failures$' %s/results/mutant.test.log | grep -v ', 0 failures' | tr '\\n' ';'" % D, shell=True, capture_output=True, text=True).stdout.strip() if built == 0 else ''
            verdict = 'killed (build)' if built != 0 else 'killed (test exit %d: %s)' % (tested, failures) if tested != 0 else 'SURVIVED'
            out.write('%s\t%s\t%.0f s\n' % (name, verdict, time.time() - started)); out.flush()
            open(base + '/' + path, 'w').write(original)
            subprocess.run('rm -rf %s/tmp/buster-*' % D, shell=True)
        out.write('finished\n')
    subprocess.run('git checkout -q . && git clean -q -fd src docs', shell=True, cwd=base, check=True)
main()
