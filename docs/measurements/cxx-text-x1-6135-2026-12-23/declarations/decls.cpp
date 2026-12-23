// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
// A clang plugin that prints a unit's declarations at namespace scope in the form of buster-wf-cxx --declarations
// (tools/wavefront/wf_cxx_print.c), for buster#6135's X1: PLACE KIND FLAGS SCOPE::NAME, from clang's own syntax tree.
//
//   clang++ -shared -fPIC -fno-rtti -std=c++17 -I/usr/lib/llvm-23/include decls.cpp -o decls.so
//   CXX_DECLS=FILE clang++ FLAGS -w -fplugin=decls.so -fsyntax-only UNIT
//
// Left out: what clang makes up by itself, instantiations that nobody wrote, static assertions and empty declarations.
#include <clang/AST/ASTConsumer.h>
#include <clang/AST/ASTContext.h>
#include <clang/AST/Decl.h>
#include <clang/AST/DeclCXX.h>
#include <clang/AST/DeclTemplate.h>
#include <clang/Frontend/CompilerInstance.h>
#include <clang/Frontend/FrontendPluginRegistry.h>
#include <clang/Lex/Preprocessor.h>
#include <cstdio>
#include <string>
#include <unordered_map>
#include <vector>

using namespace clang;

namespace
{
std::unordered_map<unsigned, unsigned> place; // a token's place in the unit, by its location
unsigned count;
std::vector<tok::TokenKind> kinds; // the tokens' own, by place
FILE* out;

long place_of(SourceLocation at)
{
    auto it = at.isValid() ? place.find(at.getRawEncoding()) : place.end();
    return it != place.end() ? (long)it->second : -1;
}

// A typedef's place behind the __attribute__((...)) in front of it, where clang starts some typedefs and others not.
long behind_attributes(long at)
{
    while (at >= 0 && (size_t)at + 1 < kinds.size() && kinds[at] == tok::kw___attribute)
    {
        long depth = 0;
        do
        {
            at += 1;
            depth += kinds[at] == tok::l_paren ? 1 : (kinds[at] == tok::r_paren ? -1 : 0);
        } while (depth != 0 && (size_t)at + 1 < kinds.size());
        at += 1;
    }
    return at;
}

std::string name_of(const NamedDecl* d)
{
    std::string s;
    const DeclarationName n = d->getDeclName();
    switch (n.getNameKind())
    {
        case DeclarationName::CXXConversionFunctionName: s = "operator type"; break;
        case DeclarationName::CXXDeductionGuideName: s = n.getCXXDeductionGuideTemplate()->getNameAsString(); break;
        default: s = d->getNameAsString(); break;
    }
    return s.empty() ? "?" : s;
}

const DeclContext* home(const DeclContext* c)
{
    while (!c->isFileContext() || isa<LinkageSpecDecl>(c) || isa<ExportDecl>(c))
    {
        c = c->getParent();
    }
    return c;
}

std::string scope_of(const DeclContext* c)
{
    std::string s;
    if (const auto* const n = dyn_cast<NamespaceDecl>(c))
    {
        s = scope_of(home(n->getParent())) + (n->isAnonymousNamespace() ? "?" : n->getNameAsString()) + "::";
    }
    return s;
}

struct Flags
{
    bool t = false, s = false, x = false, d = false;
};

void print(const char* kind, Flags f, const Decl* at, const NamedDecl* d, SourceLocation begin)
{
    // A member has its outermost class's name.
    const NamedDecl* shown = d;
    bool member = false;
    for (const DeclContext* c = d->getDeclContext(); !c->isFileContext(); c = c->getParent())
    {
        if (const auto* const r = dyn_cast<CXXRecordDecl>(c))
        {
            shown = r;
            member = true;
        }
    }
    // clang puts `struct N::A {}` in N even when A was declared in an inline namespace of N.
    if (const auto* const r = dyn_cast<CXXRecordDecl>(shown))
    {
        shown = r->getFirstDecl();
    }
    std::string flags = std::string(f.t ? "t" : "") + (f.s ? "s" : "") + (f.x ? "x" : "") + (f.d ? "d" : "") + (member ? "m" : "");
    const long at_place = isa<TypedefNameDecl>(d) ? behind_attributes(place_of(begin)) : place_of(begin);
    fprintf(out, "%ld %s %s %s%s\n", at_place, kind, flags.empty() ? "-" : flags.c_str(), scope_of(home(shown->getDeclContext())).c_str(), name_of(shown).c_str());
}

// Also moves the start to the outer headers, where clang starts a member's definition only sometimes.
template <class T> void lists(const T* d, Flags& f, SourceLocation& begin)
{
    for (const TemplateParameterList* const l : d->getTemplateParameterLists())
    {
        (l->size() != 0 ? f.t : f.s) = true;
    }
    if (!d->getTemplateParameterLists().empty())
    {
        begin = d->getTemplateParameterLists()[0]->getTemplateLoc();
    }
}

void visit(const Decl* d);

// `struct B` that a class's list of bases or its body mentions first declares B in the namespace. The former are rows
// too. With CXX_HIDDEN set, those in a body are listed as `hidden`.
void visit_hidden(const CXXRecordDecl* r, bool nested)
{
    for (const Decl* d : r->decls())
    {
        const auto* const c = dyn_cast<CXXRecordDecl>(isa<ClassTemplateDecl>(d) ? cast<ClassTemplateDecl>(d)->getTemplatedDecl() : d);
        if (c != nullptr && !c->isImplicit())
        {
            if (c->getDeclContext()->getRedeclContext()->isFileContext())
            {
                const bool head = !nested && r->getASTContext().getSourceManager().isBeforeInTranslationUnit(c->getBeginLoc(), r->getBraceRange().getBegin());
                if (c->getPreviousDecl() == nullptr && (head || getenv("CXX_HIDDEN") != nullptr))
                {
                    print(head ? "class" : "hidden", Flags(), c, c, c->getBeginLoc());
                }
            }
            else if (c->isThisDeclarationADefinition())
            {
                visit_hidden(c, true);
            }
        }
    }
}

void visit_all(const DeclContext* c)
{
    for (const Decl* d : c->decls())
    {
        visit(d);
    }
}

void visit(const Decl* d)
{
    if (const auto* const l = dyn_cast<LinkageSpecDecl>(d))
    {
        visit_all(l);
        return;
    }
    if (d->isImplicit())
    {
        return;
    }
    Flags f;
    SourceLocation begin = d->getBeginLoc();
    const Decl* entity = d;
    if (const auto* const t = dyn_cast<TemplateDecl>(d))
    {
        f.t = true;
        entity = t->getTemplatedDecl() != nullptr ? t->getTemplatedDecl() : d;
    }
    if (const auto* const n = dyn_cast<NamespaceDecl>(d))
    {
        f.d = true;
        print("namespace", f, d, n, begin);
        visit_all(n);
    }
    else if (const auto* const a = dyn_cast<NamespaceAliasDecl>(d))
    {
        print("namespace-alias", f, d, a, begin);
    }
    else if (const auto* const u = dyn_cast<UsingDirectiveDecl>(d))
    {
        fprintf(out, "%ld directive - %s%s\n", place_of(begin), scope_of(home(u->getDeclContext())).c_str(), name_of(u->getNominatedNamespaceAsWritten()).c_str());
    }
    else if (isa<UsingDecl>(d) || isa<UsingEnumDecl>(d) || isa<UnresolvedUsingValueDecl>(d) || isa<UnresolvedUsingTypenameDecl>(d))
    {
        print("using", f, d, cast<NamedDecl>(d), begin);
    }
    else if (const auto* const y = dyn_cast<TypedefNameDecl>(entity))
    {
        print("type", f, d, y, begin);
    }
    else if (const auto* const c = dyn_cast<CXXRecordDecl>(entity))
    {
        if (!c->isLambda())
        {
            if (const auto* const s = dyn_cast<ClassTemplateSpecializationDecl>(c))
            {
                f.t = isa<ClassTemplatePartialSpecializationDecl>(s);
                f.x = s->isExplicitInstantiationOrSpecialization() && !s->isExplicitSpecialization();
                f.s = !f.x;
            }
            lists(c, f, begin);
            f.d = c->isThisDeclarationADefinition();
            if (!f.x) // an explicit instantiation has a node of its own
            {
                print("class", f, d, c, begin);
                if (f.d)
                {
                    visit_hidden(c, false);
                }
            }
        }
    }
    else if (const auto* const e = dyn_cast<EnumDecl>(entity))
    {
        lists(e, f, begin);
        f.d = e->isThisDeclarationADefinition();
        print("enum", f, d, e, begin);
        for (const EnumConstantDecl* k : e->enumerators())
        {
            if (!e->isScoped() && f.d && e->getDeclContext()->getRedeclContext()->isFileContext())
            {
                fprintf(out, "%ld enumerator - %s%s\n", place_of(k->getLocation()), scope_of(home(e->getDeclContext())).c_str(), name_of(k).c_str());
            }
        }
    }
    else if (const auto* const v = dyn_cast<VarDecl>(entity))
    {
        lists(v, f, begin);
        f.s = f.s || isa<VarTemplateSpecializationDecl>(v);
        f.t = f.t || isa<VarTemplatePartialSpecializationDecl>(v);
        // clang calls a member template's constexpr specialization outside of its class no definition, though it is the only one.
        // A static member's declaration outside of its class is its definition, or repeats a constexpr one: `d` for both.
        const bool repeated = v->isStaticDataMember() && v->isOutOfLine() && v->getTemplateSpecializationKind() != TSK_ExplicitSpecialization;
        f.d = v->isThisDeclarationADefinition() == VarDecl::Definition || (isa<VarTemplateSpecializationDecl>(v) && v->hasInit()) || repeated;
        const TemplateSpecializationKind k = v->getTemplateSpecializationKind();
        if (k == TSK_Undeclared || k == TSK_ExplicitSpecialization)
        {
            print("variable", f, d, v, begin);
        }
    }
    else if (const auto* const b = dyn_cast<BindingDecl>(d))
    {
        fprintf(out, "%ld binding - %s%s\n", place_of(b->getLocation()), scope_of(home(b->getDeclContext())).c_str(), name_of(b).c_str());
    }
    else if (const auto* const n = dyn_cast<FunctionDecl>(entity))
    {
        lists(n, f, begin);
        f.s = f.s || n->getTemplateSpecializationKind() == TSK_ExplicitSpecialization;
        // clang keeps the `= delete` of a member's explicit specialization on the declaration that it made up itself.
        f.d = n->isThisDeclarationADefinition() || n->isDeletedAsWritten() || n->isExplicitlyDefaulted() || (f.s && n->getCanonicalDecl()->isDeletedAsWritten());
        print(isa<CXXDeductionGuideDecl>(n) ? "guide" : "function", f, d, n, begin);
    }
    else if (const auto* const c = dyn_cast<ConceptDecl>(d))
    {
        print("concept", f, d, c, begin);
    }
    else if (const auto* const i = dyn_cast<ExplicitInstantiationDecl>(d))
    {
        const NamedDecl* const s = i->getSpecialization();
        f.x = true;
        print(isa<CXXRecordDecl>(s) ? "class" : (isa<VarDecl>(s) ? "variable" : "function"), f, d, s, begin);
    }
    else if (isa<FileScopeAsmDecl>(d))
    {
        fprintf(out, "%ld asm d %s?\n", place_of(begin), scope_of(home(d->getDeclContext())).c_str());
    }
    else if (!isa<StaticAssertDecl>(d) && !isa<EmptyDecl>(d) && !isa<UsingShadowDecl>(d))
    {
        fprintf(out, "%ld other-%s - ?\n", place_of(begin), d->getDeclKindName());
    }
}

struct Consumer : ASTConsumer
{
    void HandleTranslationUnit(ASTContext& context) override
    {
        visit_all(context.getTranslationUnitDecl());
        fclose(out);
    }
};

struct Action : PluginASTAction
{
    std::unique_ptr<ASTConsumer> CreateASTConsumer(CompilerInstance& ci, llvm::StringRef) override
    {
        const char* const path = getenv("CXX_DECLS");
        out = fopen(path != nullptr ? path : "/dev/null", "w");
        ci.getPreprocessor().setTokenWatcher([](const Token& t)
        {
            if (!t.isAnnotation() && t.isNot(tok::eof))
            {
                place[t.getLocation().getRawEncoding()] = count++;
                kinds.push_back(t.getKind());
            }
        });
        return std::make_unique<Consumer>();
    }
    bool ParseArgs(const CompilerInstance&, const std::vector<std::string>&) override { return true; }
    ActionType getActionType() override { return ReplaceAction; }
};
}

static FrontendPluginRegistry::Add<Action> registered("cxx-decls", "buster#6135: declarations at namespace scope");
