// buster#6135, X0.5: how many functions each call could mean, a clang plugin.
//   clang++ -fplugin=calls.so -fsyntax-only ...   with X0_CALLS=output file
// A row: where (plain: code that is no template's; instance: a template's instance; definition: a settled call in a template),
// then the functions of the callee's name in its class or namespace, those that take this many arguments, and of these the ones
// whose parameters' class templates are those of the arguments or of their bases (a parameter that is a template's own T fits
// anything). Argument-dependent lookup in further namespaces isn't followed.
#include "clang/AST/ASTContext.h"
#include "clang/AST/DeclTemplate.h"
#include "clang/AST/ExprCXX.h"
#include "clang/AST/RecursiveASTVisitor.h"
#include "clang/Frontend/CompilerInstance.h"
#include "clang/Frontend/FrontendPluginRegistry.h"
#include "llvm/ADT/SmallPtrSet.h"
#include <cstdio>
#include <cstdlib>

using namespace clang;

namespace
{
FILE* out;

struct Calls : RecursiveASTVisitor<Calls>
{
    ASTContext& context;
    const char* where = "plain";
    explicit Calls(ASTContext& c) : context(c) {}
    bool shouldVisitTemplateInstantiations() const { return true; }

    static const TemplateDecl* head(QualType t)
    {
        t = t.getNonReferenceType().getUnqualifiedType();
        if (const auto* const s = t->getAs<TemplateSpecializationType>())
        {
            return s->isTypeAlias() ? nullptr : cast_or_null<TemplateDecl>(s->getTemplateName().getAsTemplateDecl() != nullptr ? s->getTemplateName().getAsTemplateDecl()->getCanonicalDecl() : nullptr);
        }
        if (const CXXRecordDecl* const r = t->getAsCXXRecordDecl())
        {
            if (const auto* const s = dyn_cast<ClassTemplateSpecializationDecl>(r))
            {
                return cast<TemplateDecl>(s->getSpecializedTemplate()->getCanonicalDecl());
            }
        }
        return nullptr;
    }

    static bool is_a(const CXXRecordDecl* r, const TemplateDecl* t)
    {
        const auto* const own = dyn_cast<ClassTemplateSpecializationDecl>(r);
        bool result = own != nullptr && own->getSpecializedTemplate()->getCanonicalDecl() == t;
        r = r->getDefinition();
        for (unsigned i = 0; !result && r != nullptr && i < r->getNumBases(); i += 1)
        {
            const CXXRecordDecl* const b = (r->bases_begin() + i)->getType()->getAsCXXRecordDecl();
            result = b != nullptr && is_a(b, t);
        }
        return result;
    }

    void count(const FunctionDecl* callee, const DeclContext* in, DeclarationName name, ArrayRef<const Expr*> args)
    {
        llvm::SmallPtrSet<const Decl*, 32> seen;
        unsigned candidates = 0;
        unsigned fit = 0;
        unsigned match = 0;
        for (const NamedDecl* d : in->getRedeclContext()->lookup(name))
        {
            d = d->getUnderlyingDecl();
            const auto* const t = dyn_cast<FunctionTemplateDecl>(d);
            const FunctionDecl* const f = t != nullptr ? t->getTemplatedDecl() : dyn_cast<FunctionDecl>(d);
            if (f == nullptr || !seen.insert(d->getCanonicalDecl()).second)
            {
                continue;
            }
            candidates += 1;
            unsigned least = 0;
            bool open = f->isVariadic();
            for (const ParmVarDecl* p : f->parameters())
            {
                least += !p->hasDefaultArg() && !p->isParameterPack();
                open = open || p->isParameterPack();
            }
            if (args.size() < least || (args.size() > f->getNumParams() && !open))
            {
                continue;
            }
            fit += 1;
            bool ok = true;
            for (unsigned i = 0; ok && i < args.size() && i < f->getNumParams() && !f->getParamDecl(i)->isParameterPack(); i += 1)
            {
                const TemplateDecl* const h = t != nullptr ? head(f->getParamDecl(i)->getType()) : nullptr;
                const CXXRecordDecl* const r = args[i]->getType()->getAsCXXRecordDecl();
                ok = h == nullptr || isa<TemplateTemplateParmDecl>(h) || (r != nullptr && is_a(r, h));
            }
            match += ok;
        }
        if (candidates != 0 && callee != nullptr)
        {
            fprintf(out, "%s\t%u\t%u\t%u\n", where, candidates, fit, match);
        }
    }

    bool VisitCallExpr(CallExpr* e)
    {
        const FunctionDecl* const f = e->isTypeDependent() ? nullptr : e->getDirectCallee();
        if (f != nullptr && f->getBuiltinID() == 0 && !isa<CXXDestructorDecl>(f) && !isa<CXXConversionDecl>(f))
        {
            ArrayRef<const Expr*> args(e->getArgs(), e->getNumArgs());
            args = isa<CXXOperatorCallExpr>(e) && isa<CXXMethodDecl>(f) && cast<CXXMethodDecl>(f)->isInstance() ? args.drop_front() : args;
            while (!args.empty() && isa<CXXDefaultArgExpr>(args.back()))
            {
                args = args.drop_back();
            }
            count(f, f->getDeclContext(), f->getDeclName(), args);
        }
        return true;
    }

    bool VisitCXXConstructExpr(CXXConstructExpr* e)
    {
        const CXXConstructorDecl* const c = e->getConstructor();
        if (!e->isTypeDependent() && !(e->isElidable() || (c->isImplicit() && c->isTrivial())))
        {
            ArrayRef<const Expr*> args(e->getArgs(), e->getNumArgs());
            while (!args.empty() && isa<CXXDefaultArgExpr>(args.back()))
            {
                args = args.drop_back();
            }
            count(c, c->getParent(), c->getDeclName(), args);
        }
        return true;
    }

    bool TraverseFunction(FunctionDecl* f)
    {
        const char* const outer = where;
        where = f->isTemplateInstantiation() ? "instance" : f->isDependentContext() ? "definition" : outer;
        const bool result = TraverseStmt(f->getBody());
        where = outer;
        return result;
    }

#define X0_FUNCTION(Kind) \
    bool Traverse##Kind(Kind* f) \
    { \
        if (f->isThisDeclarationADefinition() && f->getBody() != nullptr) \
        { \
            if (auto* const c = dyn_cast<CXXConstructorDecl>(f)) \
            { \
                const char* const outer = where; \
                where = f->isTemplateInstantiation() ? "instance" : f->isDependentContext() ? "definition" : outer; \
                for (CXXCtorInitializer* i : c->inits()) \
                { \
                    TraverseStmt(i->getInit()); \
                } \
                where = outer; \
            } \
            return TraverseFunction(f); \
        } \
        return true; \
    }
    X0_FUNCTION(FunctionDecl)
    X0_FUNCTION(CXXMethodDecl)
    X0_FUNCTION(CXXConstructorDecl)
    X0_FUNCTION(CXXDestructorDecl)
    X0_FUNCTION(CXXConversionDecl)
};

struct Consumer : ASTConsumer
{
    void HandleTranslationUnit(ASTContext& c) override
    {
        Calls(c).TraverseDecl(c.getTranslationUnitDecl());
        fclose(out);
    }
};

struct Action : PluginASTAction
{
    std::unique_ptr<ASTConsumer> CreateASTConsumer(CompilerInstance&, llvm::StringRef) override
    {
        const char* const path = getenv("X0_CALLS");
        out = fopen(path != nullptr ? path : "/dev/null", "w");
        return std::make_unique<Consumer>();
    }
    bool ParseArgs(const CompilerInstance&, const std::vector<std::string>&) override { return true; }
    ActionType getActionType() override { return ReplaceAction; }
};
}

static FrontendPluginRegistry::Add<Action> registered("x0-calls", "buster#6135 X0.5 candidates");
