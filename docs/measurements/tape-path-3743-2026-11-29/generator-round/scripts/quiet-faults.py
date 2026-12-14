#!/usr/bin/env python3
# mk.py NAME: build mutant NAME of the front harness into /tmp/claude-0/mut/front-NAME
import sys, os, shutil, subprocess
name = sys.argv[1]
M = {
 'f1': ("        else if (s > start && s[-1] == '\\\\')\n        {\n            target = s - 1;", "        else if (s > start && s[-1] == '\\\\' && s == NULL)\n        {\n            target = s - 1;"),
 'f2': ("if (joints != 0 || (base == from && from[-1] == '/' && from[0] == '\\\\'))", "if ((base == from && from[-1] == '/' && from[0] == '\\\\'))"),
 'f3': ("else if (edge[-1] == '/')\n                    {\n                        // `/*/`", "else if (edge[-1] == '/' && edge == NULL)\n                    {\n                        // `/*/`"),
 'f4': ("found = first && r > start && r[-1] == '\\\\' ? 3 : 1;", "found = 1;"),
 'f5': ("                        target = edge;\n                        found = 2;", "                        target = edge;\n                        found = 1;"),
 'f6': ("uint64_t keep = _bzhi_u64(~UINT64_C(0), (uint32_t)(line - base));\n            uint32_t found = 0;", "uint64_t keep = _bzhi_u64(~UINT64_C(0), (uint32_t)(line - base) - 2u);\n            uint32_t found = 0;"),
 'f7': ("_kor_mask64(_mm512_cmpeq_epi8_mask(v, byte_hash), _mm512_mask_cmpeq_epi8_mask(_mm512_cmpeq_epi8_mask(v, byte_percent), v1, byte_colon))", "_kor_mask64(_mm512_cmpeq_epi8_mask(v, byte_hash), 0)"),
 'f8': ("const __mmask64 raws = raw_strings ? _mm512_mask_cmpeq_epi8_mask(_mm512_cmpeq_epi8_mask(v, byte_r), v1, byte_double) : 0;\n            if (_kortestz", "const __mmask64 raws = 0;\n            if (_kortestz"),
 'f9': ("marks |= starts ? maybe & (0u - maybe) : 0u;", "marks |= starts && w == NULL ? maybe & (0u - maybe) : 0u;"),
 'f11': ("                    memset(&carry, 0, sizeof(carry));\n                    carry.fresh = 1;\n                }\n            }\n        }", "                    memset(&carry, 0, sizeof(carry));\n                    carry.fresh = 0;\n                }\n            }\n        }"),
 'f12': ("if (((joints >> last) >> 1) != 0)", "if (((joints >> last) >> 1) != 0 && base == NULL)"),
 'f13': ("if (joints != 0 || (base == from && from[-1] == '/' && from[0] == '\\\\'))", "if (joints != 0)"),
 'f15': ("line = base + (64u - (uint32_t)_lzcnt_u64(newline));", "line = base + (63u - (uint32_t)_lzcnt_u64(newline));"),
 'f16': ("if (q < end && q > hold && carry.in_comment == 0)", "if (q < end && q > hold)"),
 'f17': ("(splices & (((slash | star) << 1) | joint))", "(splices & (((slash | star) << 1)))"),
 'f18': ("| opens | closes_all | (slash & next_slash) | raws;", "| opens | closes_all | (slash & next_slash);"),
 'f22': ("const uint64_t closes = star & _mm512_cmpeq_epi8_mask(v1, byte_slash);\n                const uint64_t joints", "const uint64_t closes = (star & _mm512_cmpeq_epi8_mask(v1, byte_slash)) | (star & _mm512_cmpeq_epi8_mask(v1, byte_star));\n                const uint64_t joints"),
 'f25': ("        const uint8_t* s = line != NULL ? line - 1 : start;\n        while (s > start && front_is_blank(s[-1]))", "        const uint8_t* s = line != NULL ? line - 1 : start;\n        while (s == NULL && front_is_blank(s[-1]))"),
 'f26': ("                        while (first && r > start && front_is_blank(r[-1]))", "                        while (first && r == NULL && front_is_blank(r[-1]))"),
 'f27': ("found = edge - 1 >= from ? 2 : 3;", "found = 2;"),
 'f28': ("                    else if (base == from)\n                    {\n                        found = 1;", "                    else if (base == from)\n                    {\n                        found = 3;"),
 'f29': ("const bool starts = w == cursor->start || (F->classes[w[-1]] & BUSTER_FRONT_CODE_LETTER) == 0 || w[-1] == 'L' || w[-1] == 'u' || w[-1] == 'U' || w[-1] == '8';", "const bool starts = w == cursor->start || (F->classes[w[-1]] & BUSTER_FRONT_CODE_LETTER) == 0;"),
 'd1': ("const uint8_t* const next = blank == mark && *mark == '#' ?", "const uint8_t* const next = *mark == '#' ?"),
 'd2': ("return newline != 0 && (backslash | raws) == 0 && closed && next <= end ? next : NULL;", "return newline != 0 && (raws) == 0 && closed && next <= end ? next : NULL;"),
 'd3': ("return newline != 0 && (backslash | raws) == 0 && closed && next <= end ? next : NULL;", "return newline != 0 && (backslash | raws) == 0 && next <= end ? next : NULL;"),
 'd4': ("const bool closed = edges == 0 || ((closes & top) != 0 && (opens & (top >> 1)) == 0);", "const bool closed = edges == 0 || ((closes & top) != 0);"),
 'd5': ("return newline != 0 && (backslash | raws) == 0 && closed && next <= end ? next : NULL;", "return newline != 0 && (backslash) == 0 && closed && next <= end ? next : NULL;"),
 'd6': ("result = known ? from : NULL;", "result = from;"),
 'd7': ("mark == q && known == q ? q : front_skip_line", "mark == q ? q : front_skip_line"),
 'd8': ("                        carry.fresh = q[-1] == '\\n';\n                        known = NULL;", "                        carry.fresh = q[-1] == '\\n';"),
}
old, new = M[name]
d = '/tmp/claude-0/mut/tree-' + name
shutil.rmtree(d, ignore_errors=True)
os.makedirs(d + '/src/buster')
shutil.copytree('/home/user/buster/src/buster/compiler', d + '/src/buster/compiler')
for extra in os.listdir('/home/user/buster/src/buster'):
    if extra != 'compiler':
        src = '/home/user/buster/src/buster/' + extra
        (shutil.copytree if os.path.isdir(src) else shutil.copy)(src, d + '/src/buster/' + extra)
p = d + '/src/buster/compiler/c_tape_front.c'
s = open(p).read()
assert s.count(old) == 1, (name, s.count(old))
open(p, 'w').write(s.replace(old, new))
r = subprocess.run(['clang', '-O2', '-march=native', '-Isrc', '-fwrapv', '-funsigned-char', '-fno-strict-aliasing', '-w', '/home/user/work/front/front_main.c', '-o', '/tmp/claude-0/mut/front-' + name], cwd=d, capture_output=True, text=True)
print(name, 'built' if r.returncode == 0 else r.stderr[:400])
shutil.rmtree(d, ignore_errors=True)
