// buster#6135, X0.3: which fact needs which, a clang plugin. It walks clang's finished tree and, for the work the tree
// doesn't show (deduction, constraints, default arguments), records what clang's instantiations asked for.
//   clang++ -fplugin=facts.so -fsyntax-only ...   with X0_FACTS=output file
//   N id kind tokens user name   a fact. Kinds: T a declaration's type, C a complete class, B a body or an initializer,
//                                V a constant's value, S a substitution of arguments, K a constraint checked,
//                                O a vtable, a VTT or type information
//   E from to rule               FROM asks for TO, in this order, by this rule
//   U from to                    code of FROM refers to TO: the object needs its definition
//   D token id rule              asked for by the text at namespace scope, in source order
//   P id                         a body that nothing asks for: read for the default check
//   R id                         a definition that the object must have
//   M id name                    a fact's symbol
//   W id first last              its text: token numbers
//   X what count                 things this plugin has no rule for
#include "clang/AST/ASTContext.h"
#include "clang/AST/CXXInheritance.h"
#include "clang/AST/DeclTemplate.h"
#include "clang/AST/ExprCXX.h"
#include "clang/AST/ExprConcepts.h"
#include "clang/AST/Mangle.h"
#include "clang/AST/RecordLayout.h"
#include "clang/AST/RecursiveASTVisitor.h"
#include "clang/AST/VTableBuilder.h"
#include "clang/Frontend/CompilerInstance.h"
#include "clang/Frontend/FrontendPluginRegistry.h"
#include "clang/Lex/Preprocessor.h"
#include "clang/Sema/Sema.h"
#include "clang/Sema/SemaConsumer.h"
#include "clang/Sema/TemplateInstCallback.h"
#include "llvm/ADT/DenseMap.h"
#include "llvm/ADT/DenseSet.h"
#include "llvm/ADT/FoldingSet.h"
#include <cstdio>
#include <deque>
#include <map>
#include <string>
#include <vector>

using namespace clang;

namespace
{
llvm::DenseMap<unsigned, unsigned> place;
unsigned count;
FILE* out;
ASTContext* context;
std::map<std::string, unsigned> unknown;

int number(SourceLocation at)
{
    auto it = at.isValid() ? place.find(at.getRawEncoding()) : place.end();
    it = it == place.end() && at.isValid() ? place.find(at.getRawEncoding() - 1) : it;
    return it == place.end() ? -1 : (int)it->second;
}

// ---------------------------------------------------------------------------
// Facts
// ---------------------------------------------------------------------------

struct Fact
{
    char kind;
    const Decl* decl;
    const Expr* expr;
    std::string name;
    std::vector<std::pair<unsigned, const char*>> needs;
    bool expanded = false;
    bool inside = false; // a lambda's body, part of the body around it
};

std::deque<Fact> facts(1);
std::map<std::pair<char, const void*>, unsigned> by_entity;
std::map<std::pair<char, uint64_t>, unsigned> by_hash;
std::deque<unsigned> todo;

unsigned make(char kind, const Decl* d, const Expr* e)
{
    facts.push_back(Fact());
    Fact& f = facts.back();
    f.kind = kind;
    f.decl = d;
    f.expr = e;
    const unsigned id = (unsigned)facts.size() - 1;
    todo.push_back(id);
    return id;
}

const Decl* whole(const Decl* d)
{
    // One declaration stands for all its redeclarations.
    return d->getCanonicalDecl();
}

unsigned fact(char kind, const Decl* d)
{
    unsigned& id = by_entity[{ kind, whole(d) }];
    if (id == 0)
    {
        id = make(kind, d, nullptr);
    }
    return id;
}

unsigned value_fact(const Expr* e)
{
    unsigned& id = by_entity[{ 'V', e }];
    if (id == 0)
    {
        id = make('V', nullptr, e);
    }
    return id;
}

std::map<std::string, unsigned> by_name;
std::map<unsigned, std::pair<const CXXRecordDecl*, QualType>> data_facts;

// A vtable (R), or a type's description (T).
unsigned data_fact(const std::string& name, const CXXRecordDecl* r, QualType t)
{
    unsigned& id = by_name[name];
    if (id == 0)
    {
        id = make('O', nullptr, nullptr);
        facts[id].name = name;
        data_facts[id] = { r, t };
    }
    return id;
}

void need(unsigned from, unsigned to, const char* rule)
{
    if (from != 0 && to != 0 && from != to)
    {
        facts[from].needs.push_back({ to, rule });
    }
}

// ---------------------------------------------------------------------------
// What the tree doesn't show: clang's instantiations, by what asks for them
// ---------------------------------------------------------------------------

std::vector<unsigned> running;
unsigned steps;
unsigned unlisted;
unsigned nested_checks;
unsigned attributes;
unsigned known_already; // the depth inside a constraint or an alias that was worked out before
bool ended; // the unit's text is read: what is left was put off

const char* const kinds[] = {
    "temp.inst: instantiation", "temp.param: default template argument", "dcl.fct.default: default argument", "temp.arg.explicit: explicit arguments substituted",
    "temp.deduct: deduced arguments substituted", "expr.prim.lambda: lambda substituted", "temp.arg: earlier arguments substituted", "temp.param: default argument checked",
    "except.spec: exception specification evaluated", "except.spec: exception specification instantiated", "expr.prim.req: requirement", "expr.prim.req.nested: nested requirement",
    "class.mem.special: special member declared", "class.compare.default: comparison declared", "class.default: special member defined", "temp.constr.decl: constraints checked",
    "temp.constr.atomic: constraint substituted", "expr.prim.req: requirement's parameters", "temp.constr.normal: constraint normalized", "over.match.oper: <=> rewritten",
    "dcl.struct.bind: binding initialized", nullptr, nullptr, "basic.types: a complete class, asked for again", "over.match.class.deduct: deduction guides", "temp.alias: alias substituted",
    "temp.func.order: partial ordering", nullptr, nullptr, "stmt.expand: expansion statement",
};

struct Callback : TemplateInstantiationCallback
{
    void initialize(const Sema&) override {}
    void finalize(const Sema&) override {}
    void atTemplateBegin(const Sema& sema, const Sema::CodeSynthesisContext& inst) override
    {
        using C = Sema::CodeSynthesisContext;
        unsigned id = 0;
        const Decl* const e = inst.Entity;
        if (known_already != 0)
        {
            // Inside work whose answer the design has already: it isn't done again.
            known_already += 1;
            return;
        }
        // The steps of one constraint's check: its evaluation, not requests of their own.
        const bool step = inst.Kind == C::ConstraintSubstitution || inst.Kind == C::ParameterMappingSubstitution || inst.Kind == C::RequirementInstantiation ||
                          inst.Kind == C::NestedRequirementConstraintsCheck || inst.Kind == C::RequirementParameterInstantiation;
        // A constraint inside another's check is reported with the outer one's arguments, so that it can't be told from the
        // same constraint on other types: it counts as a part of the outer check.
        const bool nested = inst.Kind == C::ConstraintsCheck && !running.empty() && facts[running.back()].kind == 'K';
        nested_checks += nested;
        if ((step || nested) && !running.empty())
        {
            running.push_back(running.back());
            asked.push_back({ 0, 0, false });
            steps += 1;
            return;
        }
        if (e == nullptr)
        {
            unknown["an event without an entity, of kind " + std::to_string((unsigned)inst.Kind)] += 1;
            id = make('K', nullptr, nullptr);
            facts[id].expanded = true;
        }
        else if (inst.Kind == C::TemplateInstantiation || inst.Kind == C::DefiningSynthesizedFunction || inst.Kind == C::Memoization)
        {
            id = isa<FunctionDecl>(e) || isa<VarDecl>(e) ? fact('B', e) : isa<CXXRecordDecl>(e) || isa<EnumDecl>(e) ? fact('C', e) : fact('T', e);
        }
        else
        {
            // One fact for each entity, purpose and list of arguments. Without the arguments nothing can be shared.
            const bool constraint = inst.Kind == C::ConstraintsCheck || step;
            // Deduction belongs to one call: another call with the same arguments does it again.
            const bool of_call = inst.Kind == C::ExplicitTemplateArgumentSubstitution || inst.Kind == C::DeducedTemplateArgumentSubstitution ||
                                 inst.Kind == C::PriorTemplateArgumentSubstitution || inst.Kind == C::DefaultTemplateArgumentInstantiation ||
                                 inst.Kind == C::DefaultTemplateArgumentChecking;
            const bool listed = !of_call && inst.Kind != C::DeclaringSpecialMember && inst.Kind != C::RewritingOperatorAsSpaceship && !inst.template_arguments().empty();
            unsigned alone = 0;
            llvm::FoldingSetNodeID key;
            key.AddInteger((unsigned)inst.Kind);
            key.AddPointer(whole(e));
            if (listed)
            {
                for (const TemplateArgument& a : inst.template_arguments())
                {
                    context->getCanonicalTemplateArgument(a).Profile(key, *context);
                }
            }
            unsigned& known = listed ? by_hash[{ constraint ? 'K' : 'S', key.computeStableHash() }] : alone;
            if (known == 0)
            {
                known = make(constraint ? 'K' : 'S', e, nullptr);
                facts[known].expanded = true;
            }
            else
            {
                known_already = 1;
            }
            id = known;
            unlisted += !listed;
        }
        const char* const rule = (unsigned)inst.Kind < sizeof(kinds) / sizeof(kinds[0]) ? kinds[inst.Kind] : nullptr;
        if (rule == nullptr)
        {
            unknown["an instantiation of kind " + std::to_string((unsigned)inst.Kind)] += 1;
        }
        unsigned from = running.empty() ? 0 : running.back();
        if (from == 0 && !ended)
        {
            // Asked for by the text being read: the function or class around it.
            const DeclContext* d = sema.CurContext;
            while (d != nullptr && !isa<FunctionDecl>(d) && !isa<CXXRecordDecl>(d) && !d->isTranslationUnit() && !isa<NamespaceDecl>(d))
            {
                d = d->getParent();
            }
            // clang enters the template's own context before it reports an instantiation: then the place in the text tells.
            const Decl* pattern = nullptr;
            if (const auto* const f = e != nullptr ? dyn_cast<FunctionDecl>(e) : nullptr)
            {
                pattern = f->getTemplateInstantiationPattern();
            }
            else if (const auto* const r = e != nullptr ? dyn_cast<CXXRecordDecl>(e) : nullptr)
            {
                pattern = r->getTemplateInstantiationPattern();
            }
            // A member function's definition is started in its class's context, once the class is complete.
            const auto* const cls = d != nullptr ? dyn_cast<CXXRecordDecl>(d) : nullptr;
            if (d != nullptr && ((pattern != nullptr && whole(cast<Decl>(d)) == whole(pattern)) || (cls != nullptr && cls->isCompleteDefinition())))
            {
                d = nullptr;
            }
            from = d == nullptr ? 0 : isa<FunctionDecl>(d) ? fact('B', cast<FunctionDecl>(d)) : isa<CXXRecordDecl>(d) ? fact('C', cast<CXXRecordDecl>(d)) : 0;
            if (from == 0)
            {
                top.push_back({ number(sema.getSourceManager().getExpansionLoc(inst.PointOfInstantiation).isValid() ? inst.PointOfInstantiation : SourceLocation()), { id, rule } });
            }
        }
        const bool to_top = from == 0 && !ended;
        asked.push_back({ from == id ? 0 : from, from != 0 ? (unsigned)facts[from].needs.size() : (unsigned)top.size() - 1u, to_top });
        need(from, id, rule != nullptr ? rule : "?");
        running.push_back(id);
    }
    void atTemplateEnd(const Sema&, const Sema::CodeSynthesisContext& inst) override
    {
        if (known_already > 1)
        {
            known_already -= 1;
            return;
        }
        known_already = 0;
        const Asked a = asked.back();
        const auto* const r = inst.Entity != nullptr ? dyn_cast<CXXRecordDecl>(inst.Entity) : nullptr;
        running.pop_back();
        asked.pop_back();
        // Only the template's attributes were copied: naming the class did that, and nothing asked for its members.
        if (r != nullptr && inst.Kind == Sema::CodeSynthesisContext::TemplateInstantiation && !r->isCompleteDefinition() && !r->isBeingDefined())
        {
            attributes += 1;
            if (a.from != 0)
            {
                facts[a.from].needs[a.at].first = 0;
            }
            else if (a.top)
            {
                top[a.at].second.first = 0;
            }
        }
    }
    struct Asked
    {
        unsigned from;
        unsigned at;
        bool top;
    };
    static std::vector<Asked> asked;
    static std::vector<std::pair<int, std::pair<unsigned, const char*>>> top; // asked for at namespace scope, by place
};
std::vector<std::pair<int, std::pair<unsigned, const char*>>> Callback::top;
std::vector<Callback::Asked> Callback::asked;

// ---------------------------------------------------------------------------
// The tree
// ---------------------------------------------------------------------------

std::vector<std::pair<unsigned, unsigned>> uses;
std::unique_ptr<ItaniumMangleContext> mangler;

unsigned vtable_fact(const CXXRecordDecl* r)
{
    std::string name;
    llvm::raw_string_ostream text(name);
    mangler->mangleCXXVTable(r, text);
    return data_fact(name, r, QualType());
}

unsigned type_fact(QualType t)
{
    std::string name;
    llvm::raw_string_ostream text(name);
    t = context->getCanonicalType(t.getUnqualifiedType());
    mangler->mangleCXXRTTI(t, text);
    return data_fact(name, nullptr, t);
}

const CXXRecordDecl* class_of(QualType t)
{
    const CXXRecordDecl* result = nullptr;
    if (!t.isNull())
    {
        result = context->getBaseElementType(t.getNonReferenceType())->getAsCXXRecordDecl();
        result = result != nullptr && result->isDependentContext() ? nullptr : result;
    }
    return result;
}

struct Reader : RecursiveASTVisitor<Reader>
{
    using Base = RecursiveASTVisitor<Reader>;
    unsigned self;
    bool evaluated = true;
    bool constant = false;

    explicit Reader(unsigned id) : self(id) {}
    bool shouldVisitImplicitCode() const { return true; }
    bool shouldVisitTemplateInstantiations() const { return false; }

    void complete(QualType t, const char* rule)
    {
        const CXXRecordDecl* const r = class_of(t);
        if (r != nullptr && r->getDefinition() != nullptr)
        {
            need(self, fact('C', r), rule);
        }
    }

    void type_of(const ValueDecl* d)
    {
        // A local's own declaration is read with the body around it.
        const DeclContext* const c = d->getDeclContext();
        const bool local = c->isFunctionOrMethod() || isa<ParmVarDecl>(d) || isa<BindingDecl>(d);
        const auto* const member = dyn_cast<CXXRecordDecl>(c);
        const auto* const made = dyn_cast<FunctionDecl>(d);
        if (!local && member != nullptr && !(made != nullptr && made->getPrimaryTemplate() != nullptr))
        {
            // A member is declared by its class.
            if (!member->isDependentContext() && !member->isLambda())
            {
                need(self, fact('C', member), "basic.lookup.qual: a class to look in");
            }
        }
        else if (!local && !isa<FieldDecl>(d))
        {
            need(self, fact('T', d), "basic.lookup: a name's declaration");
        }
        if (const auto* const f = dyn_cast<FunctionDecl>(d))
        {
            const FunctionDecl* const written = f->getTemplateInstantiationPattern() != nullptr ? f->getTemplateInstantiationPattern() : f;
            if (written->getDeclaredReturnType()->getContainedDeducedType() != nullptr && f->getDefinition() != nullptr)
            {
                need(self, fact('B', f), "dcl.spec.auto: a deduced return type");
            }
        }
    }

    void use(const Decl* d)
    {
        if (d != nullptr && evaluated)
        {
            uses.push_back({ self, fact('B', d) });
        }
    }

    void destroy(QualType t)
    {
        const CXXRecordDecl* const r = class_of(t);
        if (r != nullptr && r->hasDefinition() && !r->hasTrivialDestructor())
        {
            use(r->getDestructor());
        }
    }

    void type_information(QualType t)
    {
        if (!t.isNull() && !t->isDependentType())
        {
            uses.push_back({ self, type_fact(t) });
            complete(t, "expr.typeid: a type's description");
        }
    }

    void run(const Expr* e)
    {
        // Every function that the constant's evaluation may enter.
        struct Calls : RecursiveASTVisitor<Calls>
        {
            Reader& reader;
            llvm::DenseSet<const Decl*>& seen;
            Calls(Reader& r, llvm::DenseSet<const Decl*>& s) : reader(r), seen(s) {}
            bool shouldVisitImplicitCode() const { return true; }
            void enter(const FunctionDecl* f)
            {
                const FunctionDecl* body = nullptr;
                if (f != nullptr && f->isConstexpr() && f->hasBody(body) && !f->isDependentContext() && seen.insert(whole(f)).second)
                {
                    need(reader.self, fact('B', f), "expr.const: a function that the constant runs");
                    TraverseStmt(body->getBody());
                    if (const auto* const c = dyn_cast<CXXConstructorDecl>(body))
                    {
                        for (const CXXCtorInitializer* i : c->inits())
                        {
                            TraverseStmt(i->getInit());
                        }
                    }
                }
            }
            bool VisitDeclRefExpr(DeclRefExpr* r)
            {
                enter(dyn_cast<FunctionDecl>(r->getDecl()));
                const auto* const v = dyn_cast<VarDecl>(r->getDecl());
                if (v != nullptr && !v->isLocalVarDeclOrParm() && v->getAnyInitializer() != nullptr && !v->getType()->isDependentType() && (v->isConstexpr() || v->getType().isConstQualified()))
                {
                    need(reader.self, fact('V', v), "expr.const: a constant that it reads");
                }
                return true;
            }
            bool VisitMemberExpr(MemberExpr* r)
            {
                enter(dyn_cast<FunctionDecl>(r->getMemberDecl()));
                return true;
            }
            bool VisitCXXConstructExpr(CXXConstructExpr* r)
            {
                enter(r->getConstructor());
                return true;
            }
        };
        llvm::DenseSet<const Decl*> seen;
        Calls calls(*this, seen);
        calls.TraverseStmt(const_cast<Expr*>(e));
    }

    // Unevaluated operands: their names are looked up, nothing is used.
    bool TraverseUnaryExprOrTypeTraitExpr(UnaryExprOrTypeTraitExpr* e)
    {
        const bool was = evaluated;
        evaluated = false;
        complete(e->getTypeOfArgument(), "expr.sizeof: a complete type");
        Base::TraverseUnaryExprOrTypeTraitExpr(e);
        evaluated = was;
        return true;
    }
    bool TraverseDecltypeTypeLoc(DecltypeTypeLoc t, bool q)
    {
        const bool was = evaluated;
        evaluated = false;
        TraverseStmt(t.getUnderlyingExpr());
        evaluated = was;
        (void)q;
        return true;
    }
    bool TraverseCXXNoexceptExpr(CXXNoexceptExpr* e)
    {
        const bool was = evaluated;
        evaluated = false;
        Base::TraverseCXXNoexceptExpr(e);
        evaluated = was;
        return true;
    }
    bool TraverseRequiresExpr(RequiresExpr* e)
    {
        const bool was = evaluated;
        evaluated = false;
        Base::TraverseRequiresExpr(e);
        evaluated = was;
        return true;
    }
    bool TraverseConstantExpr(ConstantExpr* e)
    {
        if (!e->isValueDependent() && !isa<IntegerLiteral>(e->IgnoreParenImpCasts()) && !isa<CXXBoolLiteralExpr>(e->IgnoreParenImpCasts()))
        {
            need(self, value_fact(e), "expr.const: a constant expression");
        }
        const bool was = evaluated;
        evaluated = false;
        Base::TraverseConstantExpr(e);
        evaluated = was;
        return true;
    }
    bool TraverseStaticAssertDecl(StaticAssertDecl* d)
    {
        if (!d->getAssertExpr()->isValueDependent())
        {
            need(self, value_fact(d->getAssertExpr()), "dcl.pre: a static assertion");
        }
        return true;
    }

    bool VisitDeclRefExpr(DeclRefExpr* e)
    {
        const ValueDecl* const d = e->getDecl();
        type_of(d);
        if (isa<FunctionDecl>(d) || (isa<VarDecl>(d) && !cast<VarDecl>(d)->isLocalVarDeclOrParm()))
        {
            // A constant variable whose value is read isn't used, but its value is.
            const auto* const v = dyn_cast<VarDecl>(d);
            if (v != nullptr && e->isNonOdrUse() == NOUR_Constant && !v->getType()->isDependentType())
            {
                need(self, fact('V', v), "basic.def.odr: a constant's value in place of the variable");
                if (v->getType()->isRecordType() || v->getType()->isArrayType())
                {
                    use(d); // a part chosen at run time is read from the object
                }
                // A constant that refers to an object: the code refers to the object.
                const VarDecl* with = nullptr;
                const Expr* const init = v->getAnyInitializer(with);
                const APValue* const value = init != nullptr && !init->isValueDependent() && v->getType()->isReferenceType() ? with->evaluateValue() : nullptr;
                if (value != nullptr && value->isLValue() && value->getLValueBase().is<const ValueDecl*>())
                {
                    use(value->getLValueBase().get<const ValueDecl*>());
                }
            }
            else
            {
                use(d);
            }
        }
        return true;
    }
    bool VisitMemberExpr(MemberExpr* e)
    {
        const ValueDecl* const d = e->getMemberDecl();
        complete(e->isArrow() ? e->getBase()->getType()->getPointeeType() : e->getBase()->getType(), "expr.ref: a member's class");
        type_of(d);
        const auto* const f = dyn_cast<CXXMethodDecl>(d);
        const bool through_table = f != nullptr && f->isVirtual() && !e->hasQualifier();
        if (isa<VarDecl>(d) || (f != nullptr && !through_table))
        {
            use(d);
        }
        else if (through_table && !e->getBase()->isTypeDependent())
        {
            // Of an object whose class is known, the function is called directly.
            use(f->getDevirtualizedMethod(e->getBase(), false));
        }
        return true;
    }
    bool VisitCXXConstructExpr(CXXConstructExpr* e)
    {
        complete(e->getType(), "class.ctor: a class to construct");
        if (!e->getConstructor()->isTrivial())
        {
            use(e->getConstructor());
        }
        return true;
    }
    bool VisitCXXInheritedCtorInitExpr(CXXInheritedCtorInitExpr* e)
    {
        use(e->getConstructor());
        return true;
    }
    bool VisitVarDecl(VarDecl* d)
    {
        // A declaration's parameters may have incomplete types; expand_function asks for a definition's.
        if (d->getType()->isDependentType() || d->isInvalidDecl() || isa<ParmVarDecl>(d))
        {
            return true;
        }
        if (d->isThisDeclarationADefinition() != VarDecl::DeclarationOnly)
        {
            complete(d->getType(), "basic.def: an object's type");
            if (d->needsDestruction(*context))
            {
                destroy(d->getType());
            }
            if (d->isStaticLocal())
            {
                uses.push_back({ self, fact('B', d) });
            }
            if (d->isLocalVarDecl() && (d->isConstexpr() || (d->getType().isConstQualified() && d->isUsableInConstantExpressions(*context))) && d->getInit() != nullptr)
            {
                need(self, fact('V', d), "dcl.constexpr: a constant's initializer");
            }
        }
        return true;
    }
    bool VisitVariableArrayTypeLoc(VariableArrayTypeLoc) { return true; }
    bool VisitCXXBindTemporaryExpr(CXXBindTemporaryExpr* e)
    {
        destroy(e->getType());
        return true;
    }
    bool VisitCXXNewExpr(CXXNewExpr* e)
    {
        complete(e->getAllocatedType(), "expr.new: a complete type");
        use(e->getOperatorNew());
        use(e->getOperatorDelete());
        if (e->isArray())
        {
            destroy(e->getAllocatedType());
        }
        return true;
    }
    bool VisitCXXDeleteExpr(CXXDeleteExpr* e)
    {
        if (!e->isTypeDependent() && !e->getArgument()->isTypeDependent())
        {
            complete(e->getDestroyedType(), "expr.delete: a complete type");
            use(e->getOperatorDelete());
            const CXXRecordDecl* const r = class_of(e->getDestroyedType());
            if (r != nullptr && r->hasDefinition() && !r->hasTrivialDestructor() && !r->getDestructor()->isVirtual())
            {
                use(r->getDestructor());
            }
        }
        return true;
    }
    bool VisitCallExpr(CallExpr* e)
    {
        if (!e->isTypeDependent())
        {
            complete(e->getType(), "expr.call: a complete result");
        }
        return true;
    }
    bool VisitCastExpr(CastExpr* e)
    {
        const CastKind k = e->getCastKind();
        if (k == CK_DerivedToBase || k == CK_UncheckedDerivedToBase || k == CK_BaseToDerived || k == CK_Dynamic)
        {
            const QualType from = e->getSubExpr()->getType();
            complete(from->isPointerType() ? from->getPointeeType() : from, "conv.ptr: a derived class");
        }
        return true;
    }
    bool VisitCXXDynamicCastExpr(CXXDynamicCastExpr* e)
    {
        if (!e->isTypeDependent() && !e->getSubExpr()->isTypeDependent() && e->getCastKind() == CK_Dynamic)
        {
            const QualType a = e->getSubExpr()->getType();
            const QualType b = e->getType();
            type_information(a->isPointerType() ? a->getPointeeType() : a);
            if (!b->isVoidPointerType())
            {
                type_information(b->isPointerType() ? b->getPointeeType() : b);
            }
        }
        return true;
    }
    bool VisitCXXTypeidExpr(CXXTypeidExpr* e)
    {
        if (!e->isTypeDependent())
        {
            const QualType t = e->isTypeOperand() ? e->getTypeOperand(*context) : e->getExprOperand()->getType();
            type_information(t.getNonReferenceType());
        }
        return true;
    }
    bool VisitCXXThrowExpr(CXXThrowExpr* e)
    {
        if (e->getSubExpr() != nullptr && !e->getSubExpr()->isTypeDependent())
        {
            type_information(e->getSubExpr()->getType());
            destroy(e->getSubExpr()->getType());
        }
        return true;
    }
    bool VisitCXXCatchStmt(CXXCatchStmt* s)
    {
        if (!s->getCaughtType().isNull() && !s->getCaughtType()->isDependentType())
        {
            type_information(s->getCaughtType().getNonReferenceType());
        }
        return true;
    }
    bool VisitCXXDefaultArgExpr(CXXDefaultArgExpr* e)
    {
        need(self, fact('S', e->getParam()), "dcl.fct.default: a default argument");
        TraverseStmt(e->getExpr());
        return true;
    }
    bool VisitCXXDefaultInitExpr(CXXDefaultInitExpr* e)
    {
        need(self, fact('S', e->getField()), "class.mem: a member's default initializer");
        TraverseStmt(e->getExpr());
        return true;
    }
    bool VisitLambdaExpr(LambdaExpr* e)
    {
        // Its body is read with the body around it, which refers to it: a function of its own in the object only.
        const CXXMethodDecl* const f = e->getCallOperator();
        unsigned& id = by_entity[{ 'B', whole(f) }];
        if (id == 0)
        {
            id = make('B', f, nullptr);
            facts[id].expanded = true;
            facts[id].inside = true;
        }
        if (evaluated)
        {
            uses.push_back({ self, id });
        }
        return true;
    }
    bool VisitTypedefTypeLoc(TypedefTypeLoc t)
    {
        const TypedefNameDecl* const d = t.getDecl();
        if (!d->getDeclContext()->isFunctionOrMethod() && !isa<CXXRecordDecl>(d->getDeclContext()))
        {
            need(self, fact('T', d), "basic.lookup: a name's declaration");
        }
        else if (const auto* const r = dyn_cast<CXXRecordDecl>(d->getDeclContext()))
        {
            if (!r->isDependentContext() && r->getDefinition() != nullptr && facts[self].decl != nullptr && whole(r) != whole(facts[self].decl))
            {
                need(self, fact('C', r), "basic.lookup.qual: a class to look in");
            }
        }
        return true;
    }
    bool VisitTagTypeLoc(TagTypeLoc) { return true; }
};

// ---------------------------------------------------------------------------
// What each fact needs
// ---------------------------------------------------------------------------

void expand_function(unsigned id, const FunctionDecl* f)
{
    const FunctionDecl* const d = f->getDefinition();
    if (d == nullptr || (d->getBody() == nullptr && !d->isDefaulted()))
    {
        return;
    }
    Reader r(id);
    if (const FunctionDecl* from = d->getTemplateInstantiationPattern())
    {
        const FunctionDecl* body = from;
        from->isDefined(body);
        need(id, fact('B', body), "temp.inst: the template's definition");
    }
    if (const auto* const m = dyn_cast<CXXMethodDecl>(d))
    {
        if (!m->getParent()->isDependentContext() && !m->getParent()->isLambda())
        {
            need(id, fact('C', m->getParent()), "class.mem: a member function's class");
        }
    }
    if (!d->isDependentContext())
    {
        r.complete(d->getReturnType(), "dcl.fct.def.general: a definition's types");
        for (const ParmVarDecl* p : d->parameters())
        {
            r.complete(p->getType(), "dcl.fct.def.general: a definition's types");
        }
    }
    if (const auto* const c = dyn_cast<CXXConstructorDecl>(d))
    {
        for (const CXXCtorInitializer* i : c->inits())
        {
            if (i->isBaseInitializer() && i->getTypeSourceInfo() != nullptr && i->isWritten())
            {
                r.TraverseTypeLoc(i->getTypeSourceInfo()->getTypeLoc());
            }
            r.TraverseStmt(i->getInit());
            // A subobject made before another part throws is destroyed (class.base.init/12).
            if (!d->isDependentContext())
            {
                r.destroy(i->isAnyMemberInitializer() ? i->getAnyMember()->getType() : i->isBaseInitializer() ? QualType(i->getBaseClass(), 0) : QualType());
            }
        }
    }
    r.TraverseStmt(d->getBody());
    const auto* const m = dyn_cast<CXXMethodDecl>(d);
    const CXXRecordDecl* const cls = m != nullptr ? m->getParent()->getDefinition() : nullptr;
    if (cls != nullptr && !cls->isDependentContext() && (isa<CXXConstructorDecl>(d) || isa<CXXDestructorDecl>(d)) && cls->isDynamicClass())
    {
        uses.push_back({ id, vtable_fact(cls) });
    }
    if (const auto* const x = dyn_cast<CXXDestructorDecl>(d))
    {
        if (!cls->isDependentContext())
        {
            for (const CXXBaseSpecifier& b : cls->bases())
            {
                r.destroy(b.getType());
            }
            for (const CXXBaseSpecifier& b : cls->vbases())
            {
                r.destroy(b.getType());
            }
            for (const FieldDecl* e : cls->fields())
            {
                r.destroy(e->getType());
            }
            if (x->isVirtual())
            {
                r.use(x->getOperatorDelete());
            }
        }
    }
}

void expand_class(unsigned id, const CXXRecordDecl* c)
{
    const CXXRecordDecl* const d = c->getDefinition();
    if (d == nullptr)
    {
        return;
    }
    Reader r(id);
    r.evaluated = false;
    if (const CXXRecordDecl* const from = d->getTemplateInstantiationPattern())
    {
        need(id, fact('C', from->getDefinition() != nullptr ? from->getDefinition() : from), "temp.inst: the template's definition");
    }
    for (const CXXBaseSpecifier& b : d->bases())
    {
        r.complete(b.getType(), "class.derived: a complete base");
        r.TraverseTypeLoc(b.getTypeSourceInfo()->getTypeLoc());
    }
    for (const Decl* m : d->decls())
    {
        if (m->isImplicit())
        {
            continue;
        }
        if (const auto* const f = dyn_cast<FieldDecl>(m))
        {
            if (!d->isDependentContext())
            {
                r.complete(f->getType(), "class.mem: a complete member");
            }
            if (f->isBitField() && !f->getBitWidth()->isValueDependent() && !isa<IntegerLiteral>(f->getBitWidth()->IgnoreParenImpCasts()))
            {
                need(id, value_fact(f->getBitWidth()), "class.bit: a width");
            }
            if (f->getTypeSourceInfo() != nullptr)
            {
                r.TraverseTypeLoc(f->getTypeSourceInfo()->getTypeLoc());
            }
        }
        else if (const auto* const n = dyn_cast<DeclaratorDecl>(m))
        {
            if (n->getTypeSourceInfo() != nullptr)
            {
                r.TraverseTypeLoc(n->getTypeSourceInfo()->getTypeLoc());
            }
        }
        else if (const auto* const t = dyn_cast<FunctionTemplateDecl>(m))
        {
            if (t->getTemplatedDecl()->getTypeSourceInfo() != nullptr)
            {
                r.TraverseTypeLoc(t->getTemplatedDecl()->getTypeSourceInfo()->getTypeLoc());
            }
        }
        else if (const auto* const t = dyn_cast<TypedefNameDecl>(m))
        {
            r.TraverseTypeLoc(t->getTypeSourceInfo()->getTypeLoc());
        }
        else if (const auto* const t = dyn_cast<TypeAliasTemplateDecl>(m))
        {
            r.TraverseTypeLoc(t->getTemplatedDecl()->getTypeSourceInfo()->getTypeLoc());
        }
        else if (const auto* const a = dyn_cast<StaticAssertDecl>(m))
        {
            r.TraverseDecl(const_cast<StaticAssertDecl*>(a));
        }
        else if (const auto* const e = dyn_cast<EnumDecl>(m))
        {
            for (const EnumConstantDecl* k : e->enumerators())
            {
                if (k->getInitExpr() != nullptr && !k->getInitExpr()->isValueDependent() && !isa<IntegerLiteral>(k->getInitExpr()->IgnoreParenImpCasts()))
                {
                    need(id, value_fact(k->getInitExpr()), "dcl.enum: an enumerator's value");
                }
            }
        }
    }
}

void expand_variable(unsigned id, const VarDecl* v)
{
    const VarDecl* const d = v->getDefinition() != nullptr ? v->getDefinition() : v;
    const Expr* const init = v->getAnyInitializer();
    Reader r(id);
    if (const VarDecl* const from = d->getTemplateInstantiationPattern())
    {
        need(id, fact('B', from), "temp.inst: the template's definition");
    }
    if (init != nullptr)
    {
        r.TraverseStmt(const_cast<Expr*>(init));
    }
    if (!d->getType()->isDependentType() && d->isThisDeclarationADefinition() != VarDecl::DeclarationOnly)
    {
        r.complete(d->getType(), "basic.def: an object's type");
        if (d->needsDestruction(*context))
        {
            r.destroy(d->getType());
        }
    }
}

// Whether the class's vtable and description are another object's.
bool elsewhere(const CXXRecordDecl* r)
{
    const CXXMethodDecl* const key = r->isDynamicClass() && r->hasDefinition() ? context->getCurrentKeyFunction(r) : nullptr;
    const FunctionDecl* body = nullptr;
    return key != nullptr && !(key->hasBody(body) || key->isDefined());
}

void expand_data(unsigned id)
{
    const auto [r, t] = data_facts[id];
    if (r != nullptr && !elsewhere(r))
    {
        need(id, fact('C', r), "class.virtual: a class's virtual functions");
        auto* const tables = cast<ItaniumVTableContext>(context->getVTableContext());
        for (const VTableComponent& c : tables->getVTableLayout(r).vtable_components())
        {
            if (c.isUsedFunctionPointerKind())
            {
                const CXXMethodDecl* const f = c.getKind() == VTableComponent::CK_FunctionPointer ? c.getFunctionDecl() : cast<CXXMethodDecl>(c.getDestructorDecl());
                if (!f->isPureVirtual())
                {
                    uses.push_back({ id, fact('B', f) });
                }
            }
            else if (c.isRTTIKind())
            {
                uses.push_back({ id, type_fact(context->getCanonicalTagType(r)) });
            }
        }
    }
    else if (r == nullptr)
    {
        const CXXRecordDecl* const c = t->getAsCXXRecordDecl();
        if (c != nullptr && c->hasDefinition() && !elsewhere(c))
        {
            for (const CXXBaseSpecifier& b : c->bases())
            {
                uses.push_back({ id, type_fact(b.getType()) });
            }
        }
        else if (t->isPointerType())
        {
            uses.push_back({ id, type_fact(t->getPointeeType().getUnqualifiedType()) });
        }
    }
}

void expand(unsigned id)
{
    const char kind = facts[id].kind;
    const Decl* const d = facts[id].decl;
    const Expr* const e = facts[id].expr;
    if (facts[id].expanded)
    {
        return;
    }
    facts[id].expanded = true;
    if (kind == 'O')
    {
        expand_data(id);
    }
    else if (kind == 'B')
    {
        if (const auto* const f = dyn_cast<FunctionDecl>(d))
        {
            expand_function(id, f);
        }
        else if (const auto* const v = dyn_cast<VarDecl>(d))
        {
            expand_variable(id, v);
        }
        else
        {
            unknown[std::string("a body of ") + d->getDeclKindName()] += 1;
        }
    }
    else if (kind == 'C')
    {
        if (const auto* const c = dyn_cast<CXXRecordDecl>(d))
        {
            expand_class(id, c);
        }
        else if (const auto* const n = dyn_cast<EnumDecl>(d))
        {
            for (const EnumConstantDecl* k : n->enumerators())
            {
                if (k->getInitExpr() != nullptr && !k->getInitExpr()->isValueDependent() && !isa<IntegerLiteral>(k->getInitExpr()->IgnoreParenImpCasts()))
                {
                    need(id, value_fact(k->getInitExpr()), "dcl.enum: an enumerator's value");
                }
            }
        }
    }
    else if (kind == 'V')
    {
        Reader r(id);
        const auto* const v = d != nullptr ? dyn_cast<VarDecl>(d) : nullptr;
        const Expr* const x = e != nullptr ? e : v != nullptr ? v->getAnyInitializer() : nullptr;
        if (v != nullptr && !v->isLocalVarDecl())
        {
            need(id, fact('B', v), "expr.const: the variable's initializer");
        }
        if (x != nullptr && !x->isValueDependent())
        {
            r.run(x);
        }
    }
    else if (kind == 'T')
    {
        Reader r(id);
        r.evaluated = false;
        if (const auto* const n = dyn_cast<DeclaratorDecl>(d))
        {
            if (n->getTypeSourceInfo() != nullptr)
            {
                r.TraverseTypeLoc(n->getTypeSourceInfo()->getTypeLoc());
            }
            const auto* const v = dyn_cast<VarDecl>(n);
            if (v != nullptr && v->getTypeSourceInfo() != nullptr && v->getTypeSourceInfo()->getType()->getContainedDeducedType() != nullptr)
            {
                need(id, fact('B', v), "dcl.spec.auto: a deduced type");
            }
        }
        else if (const auto* const t = dyn_cast<TypedefNameDecl>(d))
        {
            r.TraverseTypeLoc(t->getTypeSourceInfo()->getTypeLoc());
        }
        else if (const auto* const k = dyn_cast<EnumConstantDecl>(d))
        {
            need(id, fact('C', cast<EnumDecl>(k->getDeclContext())), "dcl.enum: an enumerator's enumeration");
        }
    }
}

// ---------------------------------------------------------------------------
// The unit
// ---------------------------------------------------------------------------

std::vector<std::pair<int, std::pair<unsigned, const char*>>> declared;
std::vector<unsigned> bodies;
std::vector<unsigned> roots;

struct Range
{
    int first;
    int last;
    unsigned id;
};
std::vector<Range> ranges; // of the bodies, which don't nest, in order

struct Walk : RecursiveASTVisitor<Walk>
{
    bool shouldVisitImplicitCode() const { return false; }
    bool shouldVisitTemplateInstantiations() const { return false; }
    bool TraverseLambdaExpr(LambdaExpr*) { return true; }
    bool VisitFunctionDecl(FunctionDecl* f)
    {
        if (f->doesThisDeclarationHaveABody() && !f->isInvalidDecl() && !f->getDeclContext()->isFunctionOrMethod())
        {
            bodies.push_back(fact('B', f));
            const int first = number(f->getBeginLoc());
            const int last = number(f->getBody() != nullptr ? f->getBody()->getEndLoc() : SourceLocation());
            if (first >= 0 && last >= first)
            {
                ranges.push_back({ first, last, bodies.back() });
            }
        }
        return true;
    }
    bool TraverseStmt(Stmt*, DataRecursionQueue* = nullptr) { return true; }
};

struct Objects : RecursiveASTVisitor<Objects>
{
    bool shouldVisitImplicitCode() const { return true; }
    bool shouldVisitTemplateInstantiations() const { return true; }
    bool VisitDecl(Decl* d)
    {
        const bool code = (isa<FunctionDecl>(d) && cast<FunctionDecl>(d)->isThisDeclarationADefinition()) ||
                          (isa<VarDecl>(d) && cast<VarDecl>(d)->isThisDeclarationADefinition() == VarDecl::Definition && !isa<ParmVarDecl>(d) && !cast<VarDecl>(d)->isLocalVarDecl());
        if (code && !d->getDeclContext()->isDependentContext() && !(isa<FunctionDecl>(d) && cast<FunctionDecl>(d)->isDependentContext()) &&
            !(isa<VarDecl>(d) && cast<VarDecl>(d)->getType()->isDependentType()) && !d->isInvalidDecl() && context->DeclMustBeEmitted(d))
        {
            roots.push_back(fact('B', d));
            if (const auto* const m = dyn_cast<CXXMethodDecl>(d))
            {
                // A class's key function brings its vtable with it.
                if (m->getParent()->isDynamicClass() && context->getCurrentKeyFunction(m->getParent()) != nullptr && whole(context->getCurrentKeyFunction(m->getParent())) == whole(m))
                {
                    roots.push_back(vtable_fact(m->getParent()));
                }
            }
        }
        return true;
    }
    bool TraverseStmt(Stmt*, DataRecursionQueue* = nullptr) { return true; }
};

void declare(const DeclContext* c)
{
    for (const Decl* d : c->decls())
    {
        const int at = number(d->getLocation());
        unsigned id = 0;
        if (d->isImplicit() || d->isInvalidDecl())
        {
            continue;
        }
        if (isa<NamespaceDecl>(d) || isa<LinkageSpecDecl>(d) || isa<ExternCContextDecl>(d))
        {
            declare(cast<DeclContext>(d));
        }
        else if (const auto* const r = dyn_cast<CXXRecordDecl>(d))
        {
            id = r->isThisDeclarationADefinition() ? fact('C', r) : 0;
        }
        else if (const auto* const t = dyn_cast<ClassTemplateDecl>(d))
        {
            id = t->getTemplatedDecl()->isThisDeclarationADefinition() ? fact('C', t->getTemplatedDecl()) : 0;
        }
        else if (const auto* const n = dyn_cast<EnumDecl>(d))
        {
            id = fact('C', n);
        }
        else if (const auto* const f = dyn_cast<FunctionTemplateDecl>(d))
        {
            id = fact('T', f->getTemplatedDecl());
        }
        else if (const auto* const v = dyn_cast<VarTemplateDecl>(d))
        {
            id = fact('T', v->getTemplatedDecl());
        }
        else if (const auto* const v = dyn_cast<VarDecl>(d))
        {
            id = fact('T', v);
            if (v->isThisDeclarationADefinition() == VarDecl::Definition && !v->getType()->isDependentType())
            {
                declared.push_back({ at, { id, "basic.scope.pdecl: a declaration" } });
                id = fact('B', v);
            }
        }
        else if (isa<FunctionDecl>(d) || isa<TypedefNameDecl>(d))
        {
            id = fact('T', d);
        }
        else if (const auto* const a = dyn_cast<StaticAssertDecl>(d))
        {
            id = a->getAssertExpr()->isValueDependent() ? 0 : value_fact(a->getAssertExpr());
        }
        if (id != 0)
        {
            declared.push_back({ at, { id, "basic.scope.pdecl: a declaration" } });
        }
    }
}

std::string symbol(const Fact& f)
{
    std::string name;
    llvm::raw_string_ostream text(name);
    if (f.kind == 'O')
    {
        text << f.name;
    }
    else if (f.kind == 'B' && isa<NamedDecl>(f.decl) && !f.decl->isInvalidDecl())
    {
        const auto* const d = cast<NamedDecl>(f.decl);
        const bool dependent = d->getDeclContext()->isDependentContext() || (isa<FunctionDecl>(d) && cast<FunctionDecl>(d)->isDependentContext()) ||
                               (isa<VarDecl>(d) && cast<VarDecl>(d)->getType()->isDependentType());
        if (!dependent && !isa<CXXDeductionGuideDecl>(d))
        {
            if (!mangler->shouldMangleDeclName(d))
            {
                text << d->getNameAsString();
            }
            else if (const auto* const c = dyn_cast<CXXConstructorDecl>(d))
            {
                mangler->mangleName(GlobalDecl(c, Ctor_Complete), text);
            }
            else if (const auto* const x = dyn_cast<CXXDestructorDecl>(d))
            {
                mangler->mangleName(GlobalDecl(x, Dtor_Complete), text);
            }
            else
            {
                mangler->mangleName(d, text);
            }
        }
    }
    return name;
}

int tokens_of(const Fact& f, int* first)
{
    int result = 0;
    *first = -1;
    if (f.decl != nullptr)
    {
        SourceRange r = f.decl->getSourceRange();
        if (f.kind == 'B' && isa<FunctionDecl>(f.decl) && cast<FunctionDecl>(f.decl)->getDefinition() != nullptr && cast<FunctionDecl>(f.decl)->getDefinition()->getBody() != nullptr)
        {
            r = cast<FunctionDecl>(f.decl)->getDefinition()->getBody()->getSourceRange();
        }
        if (f.kind == 'C' && isa<TagDecl>(f.decl) && cast<TagDecl>(f.decl)->getDefinition() != nullptr)
        {
            r = cast<TagDecl>(f.decl)->getDefinition()->getBraceRange();
        }
        const int a = number(r.getBegin());
        const int b = number(r.getEnd());
        result = a >= 0 && b >= a ? b - a + 1 : 0;
        *first = a;
    }
    return result;
}

struct Consumer : SemaConsumer
{
    void InitializeSema(Sema& sema) override
    {
        sema.TemplateInstCallbacks.push_back(std::make_unique<Callback>());
    }
    void Initialize(ASTContext& c) override
    {
        context = &c;
    }
    void HandleTranslationUnit(ASTContext& c) override
    {
        SourceManager& files = c.getSourceManager();
        mangler.reset(cast<ItaniumMangleContext>(c.createMangleContext()));
        declare(c.getTranslationUnitDecl());
        Walk().TraverseDecl(c.getTranslationUnitDecl());
        Objects().TraverseDecl(c.getTranslationUnitDecl());
        std::sort(ranges.begin(), ranges.end(), [](const Range& a, const Range& b) { return a.first < b.first; });
        std::vector<std::pair<int, std::pair<unsigned, const char*>>> outside;
        for (const auto& t : Callback::top)
        {
            if (t.second.first == 0)
            {
                continue;
            }
            auto it = std::upper_bound(ranges.begin(), ranges.end(), t.first, [](int at, const Range& r) { return at < r.first; });
            const bool in_body = it != ranges.begin() && t.first >= 0 && std::prev(it)->last >= t.first;
            if (in_body)
            {
                need(std::prev(it)->id, t.second.first, t.second.second != nullptr ? t.second.second : "?");
            }
            else
            {
                outside.push_back(t);
            }
        }
        Callback::top = outside;
        while (!todo.empty())
        {
            const unsigned id = todo.front();
            todo.pop_front();
            expand(id);
        }
        for (unsigned id = 1; id < facts.size(); id += 1)
        {
            const Fact& f = facts[id];
            const SourceLocation at = f.decl != nullptr ? files.getExpansionLoc(f.decl->getLocation()) : f.expr != nullptr ? files.getExpansionLoc(f.expr->getBeginLoc()) : SourceLocation();
            const bool made = f.decl != nullptr && ((isa<FunctionDecl>(f.decl) && cast<FunctionDecl>(f.decl)->isTemplateInstantiation()) ||
                                                    (isa<CXXRecordDecl>(f.decl) && cast<CXXRecordDecl>(f.decl)->getTemplateInstantiationPattern() != nullptr) ||
                                                    (isa<VarDecl>(f.decl) && cast<VarDecl>(f.decl)->getTemplateInstantiationPattern() != nullptr));
            int first;
            const int tokens = tokens_of(f, &first);
            fprintf(out, "N %u %c %d %d %d %s\n", id, f.inside ? 'L' : f.kind, f.inside ? 0 : tokens, at.isValid() && files.isInMainFile(at), made,
                    f.decl != nullptr && isa<NamedDecl>(f.decl) ? cast<NamedDecl>(f.decl)->getNameAsString().c_str() : "-");
            if (tokens > 0 && !f.inside)
            {
                fprintf(out, "W %u %d %d\n", id, first, first + tokens - 1);
            }
            for (const auto& n : f.needs)
            {
                if (n.first == 0)
                {
                    continue;
                }
                fprintf(out, "E %u %u %s\n", id, n.first, n.second);
            }
            const std::string name = symbol(f);
            if (!name.empty())
            {
                fprintf(out, "M %u %s\n", id, name.c_str());
            }
        }
        for (const auto& u : uses)
        {
            fprintf(out, "U %u %u\n", u.first, u.second);
        }
        for (const auto& d : declared)
        {
            fprintf(out, "D %d %u %s\n", d.first, d.second.first, d.second.second);
        }
        for (const auto& d : Callback::top)
        {
            fprintf(out, "D %d %u %s\n", d.first, d.second.first, d.second.second != nullptr ? d.second.second : "?");
        }
        for (unsigned b : bodies)
        {
            fprintf(out, "P %u\n", b);
        }
        for (unsigned r : roots)
        {
            fprintf(out, "R %u\n", r);
        }
        fprintf(out, "Y steps %u\nY facts-without-arguments %u\nY nested-checks %u\nY attributes %u\n", steps, unlisted, nested_checks, attributes);
        for (const auto& u : unknown)
        {
            fprintf(out, "X %u %s\n", u.second, u.first.c_str());
        }
        fclose(out);
    }
};

struct Action : PluginASTAction
{
    std::unique_ptr<ASTConsumer> CreateASTConsumer(CompilerInstance& ci, llvm::StringRef) override
    {
        const char* const path = getenv("X0_FACTS");
        out = fopen(path != nullptr ? path : "/dev/null", "w");
        ci.getPreprocessor().setTokenWatcher([](const Token& t)
        {
            if (t.is(tok::eof))
            {
                ended = true;
            }
            else if (!t.isAnnotation())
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

static FrontendPluginRegistry::Add<Action> registered("x0-facts", "buster#6135 X0.3 fact graph");
