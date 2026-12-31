from pathlib import Path
src=Path('src/buster/compiler/pp.c').read_text()
a='            wf_cond_hdr_build_cold(eng, pool, target, src_start, src_end);'
assert src.count(a)==1
src=src.replace(a,'            (void)write(2, "index-build ", 12);\n'+a)
a='    const bool result = cond != 0u && cond <= BUSTER_WF_CH_MAX && wf_dm_ensure_cold(eng) != NULL;'
assert src.count(a)==1
src=src.replace(a,a+'\n    if (result) (void)write(2, "indexed ", 8);\n    if (cond == 255u) (void)write(2, "declined ", 9);')
Path('build/trace/buster/compiler/pp.c').write_text(src)
