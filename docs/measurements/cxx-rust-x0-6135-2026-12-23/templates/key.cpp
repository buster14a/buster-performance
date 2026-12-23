// buster#6135, X0.2: the answer key, a clang plugin. For each function that is a template or a member of one it prints the
// body's tokens, every expression with clang's verdict on what depends on the arguments, and what clang instantiates.
//   clang++ -fplugin=key.so -fsyntax-only ...   with X0_KEY=output file
// Token numbers count what the preprocessor hands out, without annotations, so they are places in the C++ tape.
//   T count                                                        all tokens
//   F id first last begin name                                     a pattern: its body's tokens, from ':' or '{' or try to '}'
//   E begin end class type-dependent value-dependent instantiation-dependent declaration     an expression in the last F's body
//   C id first last name                                           a class template's or its member class's '{' to '}'
//   I F|C id hash                                                  one instantiation, in clang's order
//   L first last class                                             a statement or declaration statement in the last F's body
#include "clang/AST/ASTContext.h"
#include "clang/AST/DeclTemplate.h"
#include "clang/AST/ExprCXX.h"
#include "clang/AST/ExprConcepts.h"
#include "clang/AST/RecursiveASTVisitor.h"
#include "clang/Frontend/CompilerInstance.h"
#include "clang/Frontend/FrontendPluginRegistry.h"
#include "clang/Lex/Preprocessor.h"
#include "clang/Sema/Sema.h"
#include "clang/Sema/SemaConsumer.h"
#include "clang/Sema/TemplateInstCallback.h"
#include "llvm/ADT/DenseMap.h"
#include "llvm/ADT/DenseSet.h"
#include "llvm/Support/xxhash.h"
#include <cstdio>
#include <vector>

using namespace clang;

namespace
{
llvm::DenseMap<unsigned, unsigned> place; // a token's location, macro expansions included, to its number
unsigned count;
FILE* out;
std::vector<const Decl*> started; // entities whose instantiation began, in order
llvm::DenseSet<const Decl*> seen;

int number(SourceLocation at)
{
    int result = -1;
    if (at.isValid())
    {
        const unsigned raw = at.getRawEncoding();
        auto it = place.find(raw);
        // The second half of a split >> lies one byte after the token.
        it = it == place.end() ? place.find(raw - 1) : it;
        result = it == place.end() ? -1 : (int)it->second;
    }
    return result;
}

struct Callback : TemplateInstantiationCallback
{
    void initialize(const Sema&) override {}
    void finalize(const Sema&) override {}
    void atTemplateBegin(const Sema&, const Sema::CodeSynthesisContext& inst) override
    {
        if (inst.Kind == Sema::CodeSynthesisContext::TemplateInstantiation && inst.Entity != nullptr &&
            (isa<FunctionDecl>(inst.Entity) || isa<CXXRecordDecl>(inst.Entity)) && seen.insert(inst.Entity).second)
        {
            started.push_back(inst.Entity);
        }
    }
    void atTemplateEnd(const Sema&, const Sema::CodeSynthesisContext&) override {}
};

struct Walk : RecursiveASTVisitor<Walk>
{
    using Base = RecursiveASTVisitor<Walk>;
    ASTContext& context;
    llvm::DenseMap<const Decl*, unsigned> functions;
    llvm::DenseMap<const Decl*, unsigned> classes;
    int first = -1; // the current pattern's body
    int last = -1;

    explicit Walk(ASTContext& c) : context(c) {}
    bool shouldVisitImplicitCode() const { return false; }
    bool shouldVisitTemplateInstantiations() const { return false; }

    bool TraverseDecl(Decl* d)
    {
        bool result = true;
        const FunctionDecl* const f = dyn_cast_or_null<FunctionDecl>(d);
        if (f != nullptr && first < 0 && f->isDependentContext() && f->doesThisDeclarationHaveABody() && !f->isDefaulted() && f->getBody() != nullptr)
        {
            int begin = number(f->getBody()->getBeginLoc());
            if (const auto* const c = dyn_cast<CXXConstructorDecl>(f))
            {
                for (const CXXCtorInitializer* i : c->inits())
                {
                    const int at = i->isWritten() ? number(i->getSourceRange().getBegin()) : -1;
                    begin = at > 0 && at - 1 < begin ? at - 1 : begin;
                }
            }
            begin_body(f, begin, number(f->getBody()->getEndLoc()), number(f->getLocation()), f->getNameAsString().c_str());
            result = Base::TraverseDecl(d);
            first = -1;
        }
        else
        {
            const CXXRecordDecl* const r = dyn_cast_or_null<CXXRecordDecl>(d);
            if (r != nullptr && r->isDependentContext() && r->isThisDeclarationADefinition() && !r->isLambda() && first < 0 && !r->isInjectedClassName())
            {
                const unsigned id = (unsigned)classes.size();
                classes[r] = id;
                fprintf(out, "C %u %d %d %s\n", id, number(r->getBraceRange().getBegin()), number(r->getBraceRange().getEnd()), r->getNameAsString().c_str());
            }
            result = Base::TraverseDecl(d);
        }
        return result;
    }

    void begin_body(const Decl* d, int begin, int end, int name, const char* text)
    {
        const unsigned id = (unsigned)functions.size();
        functions[d] = id;
        first = begin;
        last = end;
        fprintf(out, "F %u %d %d %d %s\n", id, first, last, name, text);
    }

    bool TraverseLambdaExpr(LambdaExpr* e)
    {
        const bool outer = first < 0 && e->isGenericLambda();
        if (outer)
        {
            begin_body(e->getCallOperator(), number(e->getBody()->getBeginLoc()), number(e->getBody()->getEndLoc()), number(e->getBeginLoc()), "<lambda>");
        }
        const bool result = Base::TraverseLambdaExpr(e);
        if (outer)
        {
            first = -1;
        }
        return result;
    }

    bool VisitExpr(Expr* e)
    {
        const int b = number(e->getBeginLoc());
        const int l = number(e->getEndLoc());
        const auto* const made = dyn_cast<CXXConstructExpr>(e);
        const auto* const self = dyn_cast<CXXThisExpr>(e);
        // Nodes that no source text spells have the range of what they wrap.
        const bool hidden = isa<ImplicitCastExpr>(e) || isa<MaterializeTemporaryExpr>(e) || isa<CXXBindTemporaryExpr>(e) || isa<ExprWithCleanups>(e) ||
                            isa<CXXDefaultArgExpr>(e) || isa<CXXDefaultInitExpr>(e) || isa<ConstantExpr>(e) || isa<OpaqueValueExpr>(e) ||
                            isa<ImplicitValueInitExpr>(e) || isa<SubstNonTypeTemplateParmExpr>(e) || isa<ArrayInitLoopExpr>(e) || isa<NoInitExpr>(e) ||
                            (made != nullptr && !isa<CXXTemporaryObjectExpr>(e)) || (self != nullptr && self->isImplicit());
        if (first >= 0 && b >= first && l <= last && l >= 0 && !hidden)
        {
            const NamedDecl* d = nullptr;
            if (const auto* const r = dyn_cast<DeclRefExpr>(e))
            {
                d = r->getDecl();
            }
            else if (const auto* const m = dyn_cast<MemberExpr>(e))
            {
                d = m->getMemberDecl();
            }
            fprintf(out, "E %d %d %s %d %d %d %d\n", b, l, e->getStmtClassName(), e->isTypeDependent(), e->isValueDependent(), e->isInstantiationDependent(),
                    d != nullptr ? number(d->getLocation()) : -1);
        }
        return true;
    }

    bool VisitStmt(Stmt* s)
    {
        if (first >= 0 && !isa<Expr>(s))
        {
            const int b = number(s->getBeginLoc());
            const int l = number(s->getEndLoc());
            if (b >= first && l <= last && l >= 0)
            {
                fprintf(out, "L %d %d %s\n", b, l, s->getStmtClassName());
            }
        }
        return true;
    }
};

struct Consumer : SemaConsumer
{
    void InitializeSema(Sema& sema) override
    {
        sema.TemplateInstCallbacks.push_back(std::make_unique<Callback>());
    }
    void HandleTranslationUnit(ASTContext& context) override
    {
        fprintf(out, "T %u\n", count);
        Walk walk(context);
        walk.TraverseDecl(context.getTranslationUnitDecl());
        PrintingPolicy policy = context.getPrintingPolicy();
        for (const Decl* d : started)
        {
            const Decl* pattern = nullptr;
            bool defined = false;
            std::string name;
            llvm::raw_string_ostream text(name);
            if (const auto* const f = dyn_cast<FunctionDecl>(d))
            {
                const FunctionDecl* const from = f->getTemplateInstantiationPattern();
                const FunctionDecl* body = from;
                pattern = from != nullptr && from->isDefined(body) ? body : from;
                defined = f->isThisDeclarationADefinition() && f->getBody() != nullptr;
                f->getNameForDiagnostic(text, policy, true);
                text << ' ' << f->getType().getCanonicalType().getAsString(policy);
            }
            else if (const auto* const r = dyn_cast<CXXRecordDecl>(d))
            {
                const CXXRecordDecl* const from = r->getTemplateInstantiationPattern();
                pattern = from != nullptr && from->getDefinition() != nullptr ? from->getDefinition() : from;
                defined = r->isThisDeclarationADefinition();
                r->getNameForDiagnostic(text, policy, true);
            }
            const auto& table = isa<FunctionDecl>(d) ? walk.functions : walk.classes;
            const auto it = pattern != nullptr ? table.find(pattern) : table.end();
            if (defined)
            {
                fprintf(out, "I %c %d %016llx\n", isa<FunctionDecl>(d) ? 'F' : 'C', it == table.end() ? -1 : (int)it->second,
                        (unsigned long long)llvm::xxh3_64bits(llvm::StringRef(name)));
            }
        }
        fclose(out);
    }
};

struct Action : PluginASTAction
{
    std::unique_ptr<ASTConsumer> CreateASTConsumer(CompilerInstance& ci, llvm::StringRef) override
    {
        const char* const path = getenv("X0_KEY");
        out = fopen(path != nullptr ? path : "/dev/null", "w");
        ci.getPreprocessor().setTokenWatcher([](const Token& t)
        {
            if (!t.isAnnotation() && t.isNot(tok::eof))
            {
                place[t.getLocation().getRawEncoding()] = count++;
            }
        });
        return std::make_unique<Consumer>();
    }
    bool ParseArgs(const CompilerInstance&, const std::vector<std::string>&) override { return true; }
    ActionType getActionType() override { return ReplaceAction; }
};
}

static FrontendPluginRegistry::Add<Action> registered("x0-key", "buster#6135 X0.2 answer key");
