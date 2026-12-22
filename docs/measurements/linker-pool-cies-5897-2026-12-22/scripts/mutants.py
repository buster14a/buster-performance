import subprocess, sys, os, shutil
tree, part = sys.argv[1], int(sys.argv[2])
P = tree + '/src/buster/compiler/executable_impl.c'
D = tree + '/src/buster/compiler/foreign_driver.c'
M = [
 ('whole-ignored', P, [("const bool whole = pool->whole[atom] != 0;", "const bool whole = false;")]),
 ('names-ignored', P, [("                if (!section)\n                {\n                    executable_frame_keep", "                if (!section && words == 0)\n                {\n                    executable_frame_keep")]),
 ('references-ignored', P, [("        if (sections)\n        {\n            executable_frame_references", "        if (sections && lanes == 0)\n        {\n            executable_frame_references")]),
 ('fixups-ignored', P, [("for (uint32_t f = 0; equal && f < a->fixup_count; f += 1)", "for (uint32_t f = 0; equal && f < a->fixup_count * 0; f += 1)"), ("for (uint32_t f = 0; f < cie->fixup_count; f += 1)", "for (uint32_t f = 0; f < cie->fixup_count * 0; f += 1)")]),
 ('pointer-cut', P, [("start -= run != 0 ? BUSTER_EXECUTABLE_CIE_POINTER_BYTES : 0;", "start -= 0;")]),
 ('in-place-link', P, [("copied = copied && (!pools || (options->stage && !shared->sequential) || executable_frame_copies", "copied = copied && (!pools || lanes != 0 || executable_frame_copies")]),
 ('first-cie-for-all', P, [("place_of[c] = pool->places[run->cies[c].id];", "place_of[c] = pool->places[run->cies[0].id];")]),
 ('own-lane-first', P, [("cie->first = cie->first && id >> 31 != 0;", "cie->first = cie->first && id != UINT32_MAX;")]),
 ('loader-relocated', P, [("if (shared->pie && !plain)", "if (shared->pie && !plain && lane_count() == 0)")]),
 ('odd-length', P, [("count = executable_load32(bytes + cache->walked_cies[c]) % 4 == 0 ? count : 0;", "count = executable_load32(bytes + cache->walked_cies[c]) % 1 == 0 ? count : 0;"), ("count = plain && executable_load32(bytes) % 4 != 0 ? 0 : count;", "count = plain && executable_load32(bytes) % 1 != 0 ? 0 : count;")]),
 ('header-address', P, [("run->marks, table + 2 * index, header->address, run->address)", "run->marks, table + 2 * index, header->address, link->atoms.address[frames->atoms[f]])")]),
 ('chunk-fixups', P, [("last = executable_fixup_at(link->fixups.offset, first, last, from + end - piece->offset);", "last = executable_fixup_at(link->fixups.offset, first, last, end - piece->offset);")]),
 ('map-sizes', D, [("capture->atom_kept_sizes != 0 ? capture->atom_kept_sizes[atom] : link->atoms.size[atom]", "capture->atom_kept_sizes == 0 ? capture->atom_kept_sizes[atom] : link->atoms.size[atom]")]),
 ('section-bits', P, [("_mm512_srli_epi32(targets, 5), sections, sizeof(uint32_t)", "_mm512_srli_epi32(targets, 6), sections, sizeof(uint32_t)")]),
 ('wrapped-address', P, [("(int64_t)(patch.base + (uint32_t)(address + offset))", "(int64_t)(patch.base + address + offset)")]),
 ('owner-place', P, [("pool->places[cies[c].id] = (uint32_t)(address + (cies[c].offset - cursor));", "pool->places[cies[c].id] = (uint32_t)(address + cies[c].offset);")]),
]
for i, (name, path, edits) in enumerate(M):
    if i % 2 != part: continue
    text = open(path).read(); new = text
    for a, b in edits:
        assert new.count(a) == 1, (name, a, new.count(a)); new = new.replace(a, b)
    open(path, 'w').write(new)
    b = subprocess.run(['./build.sh'], cwd=tree, capture_output=True, text=True)
    if b.returncode: print(name, 'DID NOT BUILD', b.stdout[-600:], b.stderr[-300:], flush=True)
    else:
        out = []
        for t in (['test-foreign'], ['test-executable']):
            r = subprocess.run(['timeout', '120', 'build/compiler'] + t, cwd=tree, capture_output=True, text=True)
            bad = [l for l in r.stdout.split('\n') if ('failure' in l or 'failed' in l) and ' 0 fail' not in l]
            out.append('%s exit %d %s' % (t[0], r.returncode, '; '.join(x.strip()[:110] for x in bad[:2])))
        caught = any('exit 0' not in o for o in out)
        print(('caught  ' if caught else 'SURVIVED'), name, '|', ' | '.join(out), flush=True)
    open(path, 'w').write(text)
