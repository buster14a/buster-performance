# mutlist.py [NAMES]: plants one mistake at a time in the rules for the lists, the layer and the untested forms; the self-test must notice each
import os, shutil, subprocess, sys
from concurrent.futures import ThreadPoolExecutor
S="/tmp/claude-0/s/784911910304/scratchpad"; T=S+"/t/pairfix/tools/wavefront"; D="/dev/shm/mlist"
L,E,V,C="wf_equiv_layer.c","wf_equiv.c","wf_equiv_vector.c","wf_equiv_cpu.c"
M=[
("proof-twice",L,"                noted = (line->values[value / 64u] >> (value % 64u) & 1u) == 0u;\n","                noted = true;\n"),
("mask-twice",L,"                    noted = (line->masks >> m & 1u) == 0u;\n","                    noted = true;\n"),
("any-rest",L,"if (line->takes && value < 256u && rest[digits + 1u] == '\\0')","if (line->takes && value < 256u)"),
("any-suffix",L,"if (strcmp(rest, eq_mask_suffixes[m]) == 0)","if (strncmp(rest, eq_mask_suffixes[m], strlen(eq_mask_suffixes[m])) == 0)"),
("covered-any-values",L," || memcmp(line->values, values, sizeof(values)) == 0);","|| true);"),
("covered-any-masks",L,"    return line->masks == masks && (","    return (line->masks != 0u || masks == 0u) && ("),
("covered-one-kind",L,"line->class == EQ_LAYER_MASKS ? (1u << (EQ_REPEATED + 1u)) - (1u << EQ_LOW_AND_NONE)","line->class == EQ_LAYER_MASKS ? (1u << EQ_REPEATED) - (1u << EQ_LOW_AND_NONE)"),
("class-not-compared",L,"known != NULL && known->class == line->class && known->takes","known != NULL && known->takes"),
("values-not-compared",L,"known->takes == line->takes && memcmp(known->values, line->values, sizeof(line->values)) == 0;","known->takes == line->takes;"),
("missing-in-list",L,"        wrong += covered && same ? 0u : 1u;\n","        wrong += covered && (same || known == NULL) ? 0u : 1u;\n"),
("missing-in-header",L,"            wrong += 1u;\n",""),
("not-covered-is-fine",L,"        wrong += covered && same ? 0u : 1u;\n","        wrong += same ? 0u : 1u;\n"),
("header-twice",L,"    if (eq_find_layer_line(layer, name) != NULL)\n","    if (eq_find_layer_line(layer, name) != NULL && layer->pending)\n"),
("value-twice-in-list",L,"            ok = (line->values[v / 64u] >> (v % 64u) & 1u) == 0u;\n",""),
("range-end-lost",L,"for (unsigned long v = first; ok && v <= last; v += 1u)","for (unsigned long v = first; ok && (v < last || first == last) && v <= last; v += 1u)"),
("any-class-in-list",L,"const bool ok = line != NULL && which < EQ_LAYER_CLASSES && ","const bool ok = line != NULL && "),
("macro-alone",L,"    if (ok && marked != (layer->count != 0u))\n","    if (ok && !marked && layer->count != 0u)\n"),
("operations-alone",L,"    if (ok && marked != (layer->count != 0u))\n","    if (ok && marked && layer->count == 0u)\n"),
("not-understood-skipped",L,"            ok = line != NULL;\n","            ok = true;\n            if (line == NULL) { layer->failed = false; continue; }\n"),
("fewer-immediates",L,'"_mm512_extracti64x4_epi64", 2u,','"_mm512_extracti64x4_epi64", 1u,'),
("more-powers",L,'"_mm512_i32gather_epi32", 4u, true','"_mm512_i32gather_epi32", 3u, true'),
("powers-lost",L,'"_mm512_mask_i32gather_epi64", 4u, true','"_mm512_mask_i32gather_epi64", 4u, false'),
("ternary-half",L,'"_mm512_ternarylogic_epi64", 256u,','"_mm512_ternarylogic_epi64", 128u,'),
("compare-more",L,'"_mm_cmp_sd_mask", 32u,','"_mm_cmp_sd_mask", 33u,'),
("rol-as-before",L,'"_mm512_rol_epi32", 256u,','"_mm512_rol_epi32", 32u,'),
("undef-unseen",L,"        ok = eq_find_layer_line(layer, name) != NULL;\n","        ok = true;\n"),
("same-immediate",L,"""eq_write_operation(out, &op, op.immediate != NULL && op.immediate->powers ? 1u << value : value,""","""eq_write_operation(out, &op, op.immediate != NULL && op.immediate->powers ? 1u << value : 0u,"""),
("pending-with-layer",E,"    else if (state == EQ_LAYER_THERE && list.pending)\n","    else if (state == EQ_LAYER_THERE && list.pending && !listed)\n"),
("absent-is-fine",E,"    else if (state == EQ_LAYER_NONE && listed && list.pending)\n","    else if (state == EQ_LAYER_NONE && listed)\n"),
("absent-with-list",E,"        rc = listed ? 1 : 2;\n","        rc = listed ? 0 : 2;\n"),
("proofs-not-noted",E,"r->verdict == EQ_PROVED && !eq_note_proof(opt->layer, r->name))","r->verdict != EQ_UNREADABLE && !eq_note_proof(opt->layer, r->name))"),
("layer-not-checked",E,"    unexpected += opt->layer != NULL ? eq_check_layer(opt->layer, opt->listed) : 0u;\n","    (void)(opt->layer != NULL ? eq_check_layer(opt->layer, opt->listed) : 0u);\n"),
("list-not-given",E,"        opt->listed = listed ? &list : NULL;\n","        opt->listed = NULL;\n"),
("verdicts-not-all",E,"const bool wrong = (unproved || exact) && ","const bool wrong = unproved && "),
("verdicts-only-turns",E,"(eq_is_field(&known[i], EQ_K_CLASS, eq_verdict_names[EQ_PROVED]) || ","(false || "),
("verdicts-only-proved",E," || eq_is_field(&known[i], EQ_K_CLASS, eq_verdict_names[EQ_PROVED_TURNS]));"," || false);"),
("pair-error-lost",E,"else if (s->why[0][0] == '\\0' || (w->opt->second == NULL && s->why[1][0] == '\\0'))","else if (s->why[0][0] == '\\0' || s->why[1][0] == '\\0')"),
("gap-unlisted",V,"    gap = kind == EQ_V_SCALAR && w->mask != 0u ? EQ_GAP_LANE : gap;\n",""),
("gap-fewer",V,'{ "expansions from memory", 36u },','{ "expansions from memory", 35u },'),
("form-undecided",V,"            case EQ_V_BLEND:\n            case EQ_V_BLEND_TOP:\n            case EQ_V_BLEND_BY: eq_wide_lanes(run, s, in, &w); break;","            case EQ_V_BLEND: eq_undecided(s, in->name); break;\n            case EQ_V_BLEND_TOP:\n            case EQ_V_BLEND_BY: eq_wide_lanes(run, s, in, &w); break;"),
("sample-none",C,"const bool wanted = t->every == 0u || i % t->every == 0u;","const bool wanted = t->every == 0u;"),
("gap-too-wide",V,"    gap = kind == EQ_V_STRETCH && w->v[0].kind == 'm' ? EQ_GAP_EXPAND : gap;\n","    gap = kind == EQ_V_STRETCH ? EQ_GAP_EXPAND : gap;\n"),
]
def one(m):
    name,f,a,b=m; d=f"{D}/{name}"; shutil.rmtree(d,ignore_errors=True); os.makedirs(d)
    for x in os.listdir(T):
        if x.startswith("wf_equiv"): shutil.copy(f"{T}/{x}",d)
    s=open(f"{d}/{f}").read()
    if s.count(a)!=1: return name,f"the text is there {s.count(a)} times",""
    open(f"{d}/{f}","w").write(s.replace(a,b)); shutil.copy(S+"/t/lgen/quick.c",d)
    r=subprocess.run(["clang","-std=c17","-O1","-march=x86-64-v3","-fno-strict-aliasing","-w","-I",d,"-I",T,"-I",S+"/t/pairfix/src",f"{d}/quick.c","-lm","-o",f"{d}/eq"],capture_output=True,text=True)
    if r.returncode: return name,"doesn't compile",r.stderr[:300]
    r=subprocess.run([f"{d}/eq"]+(["forms"] if f in (V,C) else []),capture_output=True,text=True,timeout=300,cwd=S); shutil.rmtree(d,ignore_errors=True)
    bad=[l for l in r.stdout.splitlines() if l.startswith("wf_equiv: ")]
    return name,"noticed" if r.returncode==1 else "NOT NOTICED" if r.returncode==0 else f"ends with {r.returncode}"," | ".join(x[10:110] for x in bad[:2])
want=sys.argv[1:]
with ThreadPoolExecutor(4) as p:
    n=missed=0
    for r in p.map(one,[m for m in M if not want or m[0] in want]): n+=1; missed+=r[1]!="noticed"; print("%-24s %s  %s"%r,flush=True)
print(n,"mistakes,",missed,"not noticed")
