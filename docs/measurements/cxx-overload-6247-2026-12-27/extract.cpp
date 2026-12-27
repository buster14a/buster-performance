// Clang 23 plugin. Call traversal and lookup follow X0 budget/calls.cpp.
// This is an offline input adapter. It does no overload resolution.
#include "tape.h"
#include "clang/AST/ASTContext.h"
#include "clang/AST/DeclTemplate.h"
#include "clang/AST/ExprCXX.h"
#include "clang/AST/RecursiveASTVisitor.h"
#include "clang/Frontend/CompilerInstance.h"
#include "clang/Frontend/FrontendPluginRegistry.h"
#include "llvm/ADT/SmallPtrSet.h"
#include <cstdio>
#include <cstdlib>
#include <vector>

using namespace clang;

namespace
{
FILE *open_output(const char *suffix)
{
    const char *path = getenv("OVERLOAD");
    FILE *f = path ? fopen((std::string(path) + suffix).c_str(), "wb") : nullptr;
    if (!f)
    {
        llvm::report_fatal_error("set OVERLOAD to a writable prefix");
    }
    return f;
}

void finish(FILE *file)
{
    if (ferror(file) || fclose(file))
    {
        llvm::report_fatal_error("writing overload data");
    }
}

struct Extract : RecursiveASTVisitor<Extract>
{
    ASTContext &ctx;
    llvm::DenseMap<const Type *, Ty> ids;
    llvm::DenseMap<const Decl *, unsigned> decls;
    std::vector<QualType> queue;
    std::vector<TapeType> types{TapeType{}};
    std::vector<Candidate> candidates;
    std::vector<Ty> terms;
    std::vector<Call> calls;
    std::vector<const FunctionDecl *> selected;
    llvm::SmallPtrSet<const Expr *, 32> move_returns;
    FILE *log = open_output(".trace");

    explicit Extract(ASTContext &c) : ctx(c) {}
    bool shouldVisitTemplateInstantiations() const { return true; }

    unsigned identity(const Decl *d)
    {
        auto result = decls.try_emplace(d->getCanonicalDecl(), unsigned(decls.size() + 1));
        return result.first->second;
    }

    // Intern unqualified canonical types. Put qualifiers and references in the low bits.
    Ty token(QualType t, bool enter = true)
    {
        Ty ref = t->isLValueReferenceType() ? Lref : t->isRValueReferenceType() ? Rref : 0;
        QualType base = t.getNonReferenceType().getCanonicalType();
        const Type *key = base.getTypePtr();
        Ty id = ids.lookup(key);
        if (!id && enter)
        {
            queue.push_back(base.getLocalUnqualifiedType());
            id = ids[key] = Ty(queue.size()) << Shift;
        }
        return id ? id | ref | (base.isConstQualified() ? Const : 0) | (base.isVolatileQualified() ? Volatile : 0) : 0;
    }

    void describe(QualType t)
    {
        TapeType info{};
        if (const auto *v = dyn_cast<TemplateTypeParmType>(t.getTypePtr()))
        {
            info.kind = v->getDepth() == 0 && v->getIndex() < MaxVars ? Variable : Dependent;
            info.var = v->getIndex();
        }
        else if (t->isPointerType())
        {
            info.kind = Pointer;
            info.element = token(t->getPointeeType());
        }
        else if (t->isArrayType())
        {
            info.kind = Array;
            for (unsigned cv = 0; cv < 4; ++cv)
            {
                auto element = ctx.getQualifiedType(t, Qualifiers::fromCVRMask(
                    (cv & Const ? Qualifiers::Const : 0) | (cv & Volatile ? Qualifiers::Volatile : 0)));
                info.pointer[cv] = token(ctx.getArrayDecayedType(element));
            }
        }
        else if (t->isDependentType())
        {
            info.kind = Dependent;
            if (const auto *s = dyn_cast<TemplateSpecializationType>(t.getTypePtr()))
            {
                if (auto *primary = dyn_cast_or_null<ClassTemplateDecl>(s->getTemplateName().getAsTemplateDecl()))
                {
                    info.head = identity(primary);
                    auto args = s->template_arguments();
                    if (args.size() == 1 && args[0].getKind() == TemplateArgument::Type)
                    {
                        info.element = token(args[0].getAsType());
                    }
                }
            }
        }
        else if (const auto *record = t->getAsCXXRecordDecl())
        {
            info.kind = Record;
            auto *def = record->getDefinition();
            info.bases = !def || def->getNumBases() != 0;
            if (const auto *s = dyn_cast<ClassTemplateSpecializationDecl>(record))
            {
                info.head = identity(s->getSpecializedTemplate());
                const auto &args = s->getTemplateArgs();
                if (args.size() == 1 && args[0].getKind() == TemplateArgument::Type)
                {
                    info.element = token(args[0].getAsType());
                }
            }
        }
        else if (t->isBooleanType()) info.kind = Boolean;
        else if (t == ctx.IntTy) info.kind = Int;
        else if (t->isIntegerType()) info.kind = ctx.isPromotableIntegerType(t) ? SmallInt : Integer;
        else if (t == ctx.FloatTy) info.kind = Float;
        else if (t == ctx.DoubleTy) info.kind = Double;
        else if (t->isRealFloatingType()) info.kind = Real;
        else if (t->isNullPtrType()) info.kind = Nullptr;
        else if (t->isVoidType()) info.kind = Void;
        types.push_back(info);
    }

    // An implicit copy can itself be the argument of a converting
    // constructor. Clang may leave that second copy around its operand.
    static const Expr *written(const Expr *expr)
    {
        const Expr *e = expr->IgnoreImplicitAsWritten();
        while (auto *ctor = dyn_cast<CXXConstructExpr>(e))
        {
            if (isa<CXXTemporaryObjectExpr>(ctor) || ctor->getParenOrBraceRange().isValid()
                || ctor->isListInitialization() || !ctor->getNumArgs())
            {
                break;
            }
            e = ctor->getArg(0)->IgnoreImplicitAsWritten();
        }
        return e;
    }

    Ty expression(const Expr *e)
    {
        e = written(e);
        Ty id = token(e->getType());
        if (move_returns.contains(e->IgnoreParens()) || e->isXValue()) id |= Rref;
        else if (e->isLValue()) id |= Lref;
        if (e->isNullPointerConstant(ctx, Expr::NPC_ValueDependentIsNotNull)) id |= Zero;
        return id;
    }

    void candidate(const NamedDecl *d, const FunctionDecl *f, const FunctionTemplateDecl *tmpl)
    {
        Candidate p{};
        p.id = identity(d);
        p.params = terms.size();
        p.count = f->getNumParams();
        if (f->isVariadic()) p.flags |= Ellipsis;
        if (tmpl)
        {
            p.flags |= Template;
            // A substitution into the return type can remove a competing
            // template even when deduction from its parameters succeeds.
            const auto result = f->getReturnType().getNonReferenceType().getCanonicalType();
            if (result->isDependentType() && !isa<TemplateTypeParmType>(result.getTypePtr()))
            {
                p.flags |= ReturnCheck;
            }
            auto *vars = tmpl->getTemplateParameters();
            p.vars = vars->size();
            if (vars->hasAssociatedConstraints()) p.flags |= Restricted;
            for (auto *v : *vars)
            {
                if (!isa<TemplateTypeParmDecl>(v)) p.flags |= OtherParam;
                if (v->isParameterPack()) p.flags |= Pack;
            }
        }
        if (f->getTrailingRequiresClause()) p.flags |= Restricted;
        if (auto *m = dyn_cast<CXXMethodDecl>(f); m && m->isInstance() && !isa<CXXConstructorDecl>(m))
        {
            p.flags |= Method;
            if (m->isConst()) p.object |= Const;
            if (m->isVolatile()) p.object |= Volatile;
            if (m->getRefQualifier() == RQ_LValue) p.object |= Lref;
            if (m->getRefQualifier() == RQ_RValue) p.object |= Rref;
        }
        for (auto *param : f->parameters())
        {
            p.least += !param->hasDefaultArg() && !param->isParameterPack();
            if (param->isParameterPack()) p.flags |= Pack;
            terms.push_back(token(param->getType()));
        }
        candidates.push_back(p);
    }

    void collect(const FunctionDecl *f, ArrayRef<const Expr *> args, Call call, ArrayRef<TemplateArgumentLoc> explicit_args = {})
    {
        while (!args.empty() && isa<CXXDefaultArgExpr>(args.back()))
        {
            args = args.drop_back();
        }
        call.first = candidates.size();
        llvm::SmallPtrSet<const Decl *, 32> seen;
        for (const NamedDecl *d : f->getDeclContext()->getRedeclContext()->lookup(f->getDeclName()))
        {
            d = d->getUnderlyingDecl();
            auto *t = dyn_cast<FunctionTemplateDecl>(d);
            auto *fn = t ? t->getTemplatedDecl() : dyn_cast<FunctionDecl>(d);
            if (fn && seen.insert(d->getCanonicalDecl()).second)
            {
                candidate(d, fn, t);
            }
        }
        if (candidates.size() != call.first)
        {
            call.count = candidates.size() - call.first;
            call.args = terms.size();
            call.argc = args.size();
            for (const auto *arg : args)
            {
                call.list |= isa<InitListExpr>(written(arg));
                terms.push_back(expression(arg));
            }
            call.explicit_count = explicit_args.size();
            for (const auto &arg : explicit_args)
            {
                const auto &a = arg.getArgument();
                terms.push_back(a.getKind() == TemplateArgument::Type ? token(a.getAsType()) : 0);
            }
            calls.push_back(call);
            selected.push_back(f);
            fprintf(log, "%zu\t%u\t%u\t%s\t%s\n", calls.size(), call.count, call.argc,
                    f->getQualifiedNameAsString().c_str(), f->getType().getAsString().c_str());
        }
    }

    bool VisitCallExpr(CallExpr *e)
    {
        auto *f = e->isTypeDependent() ? nullptr : e->getDirectCallee();
        if (f && !f->getBuiltinID() && !isa<CXXDestructorDecl>(f) && !isa<CXXConversionDecl>(f))
        {
            Call call{};
            ArrayRef<const Expr *> args(e->getArgs(), e->getNumArgs());
            if (isa<CXXOperatorCallExpr>(e))
            {
                call.kind = OperatorCall;
                if (auto *m = dyn_cast<CXXMethodDecl>(f); m && m->isInstance())
                {
                    call.object = expression(args.front());
                    args = args.drop_front();
                }
            }
            else if (auto *m = dyn_cast<CXXMemberCallExpr>(e))
            {
                call.kind = MemberCall;
                if (auto *obj = m->getImplicitObjectArgument())
                {
                    const Expr *base = written(obj);
                    call.object = base->getType()->isPointerType() ? token(base->getType()->getPointeeType()) | Lref : expression(base);
                }
            }
            const Expr *name = e->getCallee()->IgnoreParenImpCasts();
            ArrayRef<TemplateArgumentLoc> explicit_args;
            if (auto *r = dyn_cast<DeclRefExpr>(name)) explicit_args = r->template_arguments();
            if (auto *m = dyn_cast<MemberExpr>(name)) explicit_args = m->template_arguments();
            collect(f, args, call, explicit_args);
        }
        return true;
    }

    // Before C++23, a named automatic object's expression still looks
    // like an lvalue after implicit casts are removed. A return tries
    // it as an xvalue first. Recognize this from the return operand.
    bool VisitReturnStmt(ReturnStmt *s)
    {
        const Expr *v = s->getRetValue();
        auto *e = v ? dyn_cast<CXXConstructExpr>(v->IgnoreImplicit()) : nullptr;
        if (e && e->getNumArgs() && !isa<CXXTemporaryObjectExpr>(e))
        {
            auto *ref = dyn_cast<DeclRefExpr>(written(e->getArg(0))->IgnoreParens());
            auto *local = ref ? dyn_cast<VarDecl>(ref->getDecl()) : nullptr;
            if (local && local->hasLocalStorage() && !local->getType()->isReferenceType()
                && !local->getType().isVolatileQualified() && !local->isStaticLocal())
            {
                move_returns.insert(ref);
            }
        }
        return true;
    }

    bool VisitCXXConstructExpr(CXXConstructExpr *e)
    {
        auto *f = e->getConstructor();
        if (!e->isTypeDependent() && !e->isElidable() && !(f->isImplicit() && f->isTrivial()))
        {
            Call call{};
            call.kind = ConstructorCall;
            call.list = e->isListInitialization();
            collect(f, {e->getArgs(), e->getNumArgs()}, call);
        }
        return true;
    }

    // As in X0, only bodies and constructor initializers inside functions.
    bool body(FunctionDecl *f)
    {
        if (f->isThisDeclarationADefinition() && f->getBody())
        {
            if (auto *ctor = dyn_cast<CXXConstructorDecl>(f))
            {
                for (auto *init : ctor->inits()) TraverseStmt(init->getInit());
            }
            TraverseStmt(f->getBody());
        }
        return true;
    }

    bool TraverseFunctionDecl(FunctionDecl *f) { return body(f); }
    bool TraverseCXXMethodDecl(CXXMethodDecl *f) { return body(f); }
    bool TraverseCXXConstructorDecl(CXXConstructorDecl *f) { return body(f); }
    bool TraverseCXXDestructorDecl(CXXDestructorDecl *f) { return body(f); }
    bool TraverseCXXConversionDecl(CXXConversionDecl *f) { return body(f); }

    void write()
    {
        for (size_t i = 0; i < queue.size(); ++i) describe(queue[i]);
        for (size_t i = 1; i < types.size(); ++i)
        {
            const auto &t = types[i];
            if (t.kind == Pointer)
            {
                if (types[t.element >> Shift].kind != Array)
                {
                    types[t.element >> Shift].pointer[t.element & Cv] = Ty(i << Shift);
                }
            }
        }
        FILE *bin = open_output(".bin");
        Header h{Magic, uint32_t(calls.size()), uint32_t(candidates.size()), uint32_t(terms.size()), uint32_t(types.size())};
        fwrite(&h, sizeof h, 1, bin);
        fwrite(calls.data(), sizeof(Call), calls.size(), bin);
        fwrite(candidates.data(), sizeof(Candidate), candidates.size(), bin);
        fwrite(terms.data(), sizeof(Ty), terms.size(), bin);
        fwrite(types.data(), sizeof(TapeType), types.size(), bin);
        finish(bin);
        finish(log);

        // Only now consult the selected declarations and specialization arguments.
        FILE *ref = open_output(".ref");
        FILE *bindings = open_output(".types");
        for (size_t i = 0; i < selected.size(); ++i)
        {
            auto *f = selected[i];
            auto *t = f->getPrimaryTemplate();
            unsigned answer = t ? identity(t) : identity(f);
            fprintf(ref, "%zu\t%u\n", i + 1, answer);
            fprintf(bindings, "%zu", i + 1);
            if (const auto *args = f->getTemplateSpecializationArgs())
            {
                for (const auto &a : args->asArray())
                {
                    fprintf(bindings, "\t%u", a.getKind() == TemplateArgument::Type ? token(a.getAsType(), false) : 0);
                }
            }
            fputc('\n', bindings);
        }
        finish(bindings);
        finish(ref);
    }
};

struct Consumer : ASTConsumer
{
    void HandleTranslationUnit(ASTContext &c) override
    {
        Extract visitor(c);
        visitor.TraverseDecl(c.getTranslationUnitDecl());
        visitor.write();
    }
};

struct Action : PluginASTAction
{
    std::unique_ptr<ASTConsumer> CreateASTConsumer(CompilerInstance &, llvm::StringRef) override
    {
        return std::make_unique<Consumer>();
    }
    bool ParseArgs(const CompilerInstance &, const std::vector<std::string> &) override { return true; }
    ActionType getActionType() override { return ReplaceAction; }
};
}
static FrontendPluginRegistry::Add<Action> registered("overload-6247", "X0 overload calls");
