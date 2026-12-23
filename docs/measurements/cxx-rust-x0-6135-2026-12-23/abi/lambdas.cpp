// buster#6135, X0.4: every closure type of a unit, with clang's number for it. A plugin:
//   clang++ -fplugin=lambdas.so -fsyntax-only ...   with X0_LAMBDAS=output file
//   C number context place kind parameters
// NUMBER is clang's in the mangled name (0: a name of the unit's own, $_N); CONTEXT is the declaration that the name is
// inside of, an instance of a template having a number of its own; PLACE is the closure's place in the unit's text, as a
// token of a macro's expansion where it is one; KIND is p for a template's own closure, whose parameters may wait, or c;
// PARAMETERS are the call operator's parameter types.
#include "clang/AST/ASTContext.h"
#include "clang/AST/DeclTemplate.h"
#include "clang/AST/RecursiveASTVisitor.h"
#include "clang/Basic/SourceManager.h"
#include "clang/Frontend/CompilerInstance.h"
#include "clang/Frontend/FrontendPluginRegistry.h"
#include <cstdio>
#include <cstdlib>
#include <map>
#include <set>

using namespace clang;

namespace
{
FILE* out;

struct Lambdas : RecursiveASTVisitor<Lambdas>
{
    ASTContext& context;
    std::map<const void*, int> ids;
    std::set<const CXXRecordDecl*> seen;
    explicit Lambdas(ASTContext& c) : context(c) {}
    bool shouldVisitTemplateInstantiations() const { return true; }
    bool shouldVisitImplicitCode() const { return true; }

    int id_of(const void* p) { return ids.try_emplace(p, (int)ids.size() + 1).first->second; }

    bool VisitLambdaExpr(LambdaExpr* e)
    {
        const CXXRecordDecl* const c = e->getLambdaClass();
        if (seen.insert(c).second)
        {
            // A variable, a data member or a parameter whose initializer has the closure; else the function or class around it.
            const Decl* const owner = c->getLambdaContextDecl();
            const DeclContext* const around = c->getDeclContext();
            const void* const place = owner != nullptr ? (const void*)owner->getCanonicalDecl() : (const void*)around->getPrimaryContext();
            const CXXMethodDecl* const call = e->getCallOperator();
            const SourceLocation at = e->getBeginLoc();
            SourceManager& sm = context.getSourceManager();
            const SourceLocation expansion = sm.getExpansionLoc(at);
            std::string text;
            for (const ParmVarDecl* p : call->parameters())
            {
                text += p->getType().getCanonicalType().getUnqualifiedType().getAsString() + ",";
            }
            text += call->isVariadic() ? "..." : "";
            for (char& x : text)
            {
                x = x == ' ' ? '~' : x;
            }
            fprintf(out, "C %u %d %u:%u %c %s\n", c->getLambdaManglingNumber(), id_of(place), expansion.getRawEncoding(), at.getRawEncoding(), c->isDependentContext() ? 'p' : 'c', text.empty() ? "-" : text.c_str());
        }
        return true;
    }
};

struct Consumer : ASTConsumer
{
    void HandleTranslationUnit(ASTContext& c) override
    {
        Lambdas(c).TraverseDecl(c.getTranslationUnitDecl());
        fclose(out);
    }
};

struct Action : PluginASTAction
{
    std::unique_ptr<ASTConsumer> CreateASTConsumer(CompilerInstance&, llvm::StringRef) override
    {
        const char* const path = getenv("X0_LAMBDAS");
        out = fopen(path != nullptr ? path : "/dev/null", "w");
        return std::make_unique<Consumer>();
    }
    bool ParseArgs(const CompilerInstance&, const std::vector<std::string>&) override { return true; }
    ActionType getActionType() override { return ReplaceAction; }
};
}

static FrontendPluginRegistry::Add<Action> registered("x0-lambdas", "buster#6135 X0.4 closure numbers");
