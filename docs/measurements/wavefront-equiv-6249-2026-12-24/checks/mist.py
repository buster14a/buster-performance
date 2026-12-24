D="/tmp/claude-0/s/784911910304/scratchpad/t/mist/"
s=open(D+"wf_equiv.c").read()
def rep(a,b):
    global s
    assert s.count(a)==1,(s.count(a),a[:100]); s=s.replace(a,b)
rep('''// Judges function I of clang's object, or the object of data that comes after all functions, or last the symbols.
''','''static const char* const mist_names[] = { "none", "condition", "operation", "offset", "constant", "left out", "register", "width", "swapped", "scale", "signedness" };
static uint64_t mist_state;
static uint32_t mist_below(uint32_t n) { mist_state = eq_mix(mist_state, 17u); return (uint32_t)(mist_state >> 30) % n; }
// Plants a mistake in IN. Returns its kind, or 0 if that kind doesn't fit.
static uint32_t mist_plant(EqInsn* in, uint32_t kind)
{
    const EqInsn old = *in;
    EqOperand* mem = NULL; EqOperand* reg = NULL; EqOperand* imm = NULL;
    for (uint32_t i = 0; i < in->count; i += 1) { EqOperand* o = &in->v[i]; if (o->kind == 'm') mem = o; if (o->kind == 'i') imm = o; if (o->kind == 'r' && (reg == NULL || mist_below(2))) reg = o; }
    const bool frame = mem && (mem->base == EQ_RSP);
    switch (kind)
    {
        case 1: if (in->op == EQ_X_J || in->op == EQ_X_SET || in->op == EQ_X_CMOV) { static const uint8_t other[16] = { 1, 0, 12, 13, 5, 4, 14, 15, 9, 8, 11, 10, 2, 3, 6, 7 }; in->cc = mist_below(2) ? in->cc ^ 1u : other[in->cc]; } break;
        case 2:
        {
            static const uint8_t swaps[][2] = { { EQ_X_ADD, EQ_X_SUB }, { EQ_X_AND, EQ_X_OR }, { EQ_X_SHL, EQ_X_SHR }, { EQ_X_INC, EQ_X_DEC }, { EQ_X_XOR, EQ_X_OR }, { EQ_X_FADD, EQ_X_FSUB }, { EQ_X_FMUL, EQ_X_FDIV }, { EQ_X_CMP, EQ_X_TEST }, { EQ_X_IMUL, EQ_X_ADD } };
            for (uint32_t i = 0; i < sizeof(swaps) / 2 && in->op == old.op; i += 1) in->op = old.op == swaps[i][0] ? swaps[i][1] : old.op == swaps[i][1] ? swaps[i][0] : in->op;
            if (in->count != 2) *in = old;
            break;
        }
        case 3: if (mem && !frame && mem->base != BUSTER_EQ_RIP) { mem->value += mist_below(2) ? 1 << mist_below(4) : -(1 << mist_below(4)); } break;
        case 4: if (imm && imm->rel == 0) { imm->value += mist_below(2) ? 1 : -1; } break;
        case 5: if (in->op != EQ_X_RET && in->op != EQ_X_JMP && in->op != EQ_X_NOP) { in->op = EQ_X_NOP; in->count = 0; in->lock = false; } break;
        case 6: if (reg && reg->reg != EQ_RSP && reg->reg != EQ_RBP) { reg->reg = (uint8_t)((reg->reg + 1 + mist_below(3)) & 15); if (reg->reg == EQ_RSP || reg->reg == EQ_RBP) reg->reg = 11; } break;
        case 7: if ((in->width == 64 || in->width == 32) && in->op != EQ_X_MOVXMM && in->op != EQ_X_PUSH && in->op != EQ_X_POP) { in->width = in->width == 64 ? 32 : 16; if (reg && in->op != EQ_X_MOVZX && in->op != EQ_X_MOVSX) reg->width = in->width; } break;
        case 8: if ((in->op == EQ_X_CMP || in->op == EQ_X_SUB || in->op == EQ_X_FCMP) && in->count == 2 && in->v[0].kind != 'i' && in->v[1].kind != 'm') { EqOperand t = in->v[0]; in->v[0] = in->v[1]; in->v[1] = t; } break;
        case 9: if (mem && mem->index < BUSTER_EQ_NO_REG) mem->scale = (mem->scale + 1) & 3; break;
        case 10: in->op = in->op == EQ_X_MOVZX ? EQ_X_MOVSX : in->op == EQ_X_MOVSX ? EQ_X_MOVZX : in->op == EQ_X_SAR ? EQ_X_SHR : in->op == EQ_X_SHR ? EQ_X_SAR : in->op == EQ_X_DIV ? EQ_X_IDIV : in->op; break;
    }
    return memcmp(&old, in, sizeof(old)) != 0 ? kind : 0;
}

// Judges function I of clang's object, or the object of data that comes after all functions, or last the symbols.
''')
rep('''            r->time = (uint32_t)((to.tv_sec - from.tv_sec) * 1000000 + (to.tv_nsec - from.tv_nsec) / 1000);
            snprintf(r->why, sizeof(r->why), "%s", run->why);
''','''            r->time = (uint32_t)((to.tv_sec - from.tv_sec) * 1000000 + (to.tv_nsec - from.tv_nsec) / 1000);
            snprintf(r->why, sizeof(r->why), "%s", run->why);
            const char* const seed = getenv("MIST");
            if (seed && (r->verdict == EQ_PROVED || r->verdict == EQ_PROVED_TURNS) && b->functions[ours].count > 3)
            {
                const EqFunction* const f = &b->functions[ours];
                mist_state = eq_mix(eq_mix(strtoull(seed, NULL, 10), r->unit * 65536u + i), r->compiler);
                uint32_t kind = 0, at = 0; EqInsn old;
                for (uint32_t tries = 0; tries < 200 && kind == 0; tries += 1) { at = mist_below(f->count); old = b->insns[f->first + at]; if (old.op == EQ_X_NOP) continue; kind = mist_plant(&b->insns[f->first + at], 1 + mist_below(10)); }
                uint32_t how = 0;
                const uint8_t v = kind ? (uint8_t)eq_judge(run, &how) : 255;
                const uint32_t line = wf_obj_insn_at(&b->o, old.addr);
                const WfObjInsn* const from2 = (const WfObjInsn*)b->o.insns.data;
                snprintf(r->why, sizeof(r->why), "MIST %s | %s | %u: %s %s | %.60s", v == 255 ? "nowhere" : eq_verdict_names[v], mist_names[kind], at, from2[line].mnemonic, from2[line].operands, run->why);
                if (v == EQ_PROVED || v == EQ_PROVED_TURNS)
                {
                    char text[2400]; int n = snprintf(text, sizeof(text), "@@ %s %s %u %s: op %u width %u cc %u reg %u/%u imm %lld/%lld\\n", eq_compilers[r->compiler], name, at, mist_names[kind], b->insns[f->first + at].op, b->insns[f->first + at].width, b->insns[f->first + at].cc, b->insns[f->first + at].v[0].reg, b->insns[f->first + at].v[1].reg, (long long)b->insns[f->first + at].v[0].value, (long long)b->insns[f->first + at].v[1].value);
                    for (uint32_t k = at > 3 ? at - 3 : 0; k < at + 7 && k < f->count && n < 2200; k += 1) { const uint32_t l2 = wf_obj_insn_at(&b->o, b->insns[f->first + k].addr); n += snprintf(text + n, sizeof(text) - (size_t)n, "%s %s %.60s\\n", k == at ? ">>" : "  ", from2[l2].mnemonic, from2[l2].operands); }
                    fputs(text, stderr);
                }
                b->insns[f->first + at] = old;
            }
''')
open(D+"wf_equiv.c","w").write(s)
