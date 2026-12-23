// buster#6135, X0.4: every complete class of a unit, as a reader knows it, and clang's layout to compare with. A plugin:
//   clang++ -fplugin=shapes.so -fsyntax-only ...   with X0_SHAPES=output file
//   R id union polymorphic pod packed max-align asked-align empty name
//   B base-id virtual                                             a base, in order
//   F class-id size align count bits overlapping asked-align packed unnamed   a member: a class (or -1 and its size and
//                                                                 alignment, in bits), COUNT of them, BITS wide or -1
//   L size data-size nv-size align nv-align primary virtual-primary own-vptr   clang's layout, in bytes, then its offsets:
//   O b|v|f offset ...                                            of the direct bases, the virtual bases, the members (bits)
#include "clang/AST/ASTContext.h"
#include "clang/AST/Attr.h"
#include "clang/AST/DeclTemplate.h"
#include "clang/AST/RecordLayout.h"
#include "clang/AST/RecursiveASTVisitor.h"
#include "clang/Frontend/CompilerInstance.h"
#include "clang/Frontend/FrontendPluginRegistry.h"
#include <cstdio>
#include <functional>
#include <map>
#include <vector>

using namespace clang;

namespace
{
FILE* out;

struct Shapes : RecursiveASTVisitor<Shapes>
{
    ASTContext& context;
    std::map<const CXXRecordDecl*, int> ids;
    explicit Shapes(ASTContext& c) : context(c) {}
    bool shouldVisitImplicitCode() const { return true; }
    bool shouldVisitTemplateInstantiations() const { return true; }

    int shape(const CXXRecordDecl* r)
    {
        r = r->getDefinition();
        auto it = ids.find(r);
        if (it != ids.end())
        {
            return it->second;
        }
        // What it is made of comes first.
        for (const CXXBaseSpecifier& b : r->bases())
        {
            shape(b.getType()->getAsCXXRecordDecl());
        }
        for (const FieldDecl* f : r->fields())
        {
            const CXXRecordDecl* const c = context.getBaseElementType(f->getType())->getAsCXXRecordDecl();
            if (c != nullptr)
            {
                shape(c);
            }
        }
        const int id = (int)ids.size();
        ids[r] = id;
        const ASTRecordLayout& l = context.getASTRecordLayout(r);
        const auto* const pack = r->getAttr<MaxFieldAlignmentAttr>();
        fprintf(out, "R %d %d %d %d %d %u %u %d %s\n", id, r->isUnion(), r->isDynamicClass(), r->isPOD(), r->hasAttr<PackedAttr>(), pack != nullptr ? pack->getAlignment() / 8 : 0, r->getMaxAlignment() / 8,
                r->isEmpty(), r->getNameAsString().empty() ? "-" : r->getNameAsString().c_str());
        for (const CXXBaseSpecifier& b : r->bases())
        {
            fprintf(out, "B %d %d\n", shape(b.getType()->getAsCXXRecordDecl()), b.isVirtual());
        }
        for (const FieldDecl* f : r->fields())
        {
            QualType t = f->getType();
            long long count = 1;
            while (const ArrayType* const a = context.getAsArrayType(t))
            {
                const auto* const fixed = dyn_cast<ConstantArrayType>(a);
                count *= fixed != nullptr ? (long long)fixed->getZExtSize() : 0;
                t = a->getElementType();
            }
            const CXXRecordDecl* const c = t->isReferenceType() ? nullptr : t->getAsCXXRecordDecl();
            const bool reference = f->getType()->isReferenceType();
            const TypeInfo info = reference ? context.getTypeInfo(context.VoidPtrTy) : context.getTypeInfo(t);
            fprintf(out, "F %d %llu %u %lld %d %d %u %d %d\n", c != nullptr ? shape(c) : -1, (unsigned long long)info.Width, info.Align, count, f->isBitField() ? (int)f->getBitWidthValue() : -1,
                    f->isPotentiallyOverlapping(), f->getMaxAlignment() / 8, f->hasAttr<PackedAttr>(), f->isUnnamedBitField());
        }
        const CXXRecordDecl* const primary = l.getPrimaryBase();
        fprintf(out, "L %lld %lld %lld %lld %lld %d %d %d\n", (long long)l.getSize().getQuantity(), (long long)l.getDataSize().getQuantity(), (long long)l.getNonVirtualSize().getQuantity(),
                (long long)l.getAlignment().getQuantity(), (long long)l.getNonVirtualAlignment().getQuantity(), primary != nullptr ? shape(primary) : -1, l.isPrimaryBaseVirtual(), l.hasOwnVFPtr());
        fprintf(out, "O b");
        for (const CXXBaseSpecifier& b : r->bases())
        {
            fprintf(out, " %lld", b.isVirtual() ? -1LL : (long long)l.getBaseClassOffset(b.getType()->getAsCXXRecordDecl()->getDefinition()).getQuantity());
        }
        fprintf(out, "\nO v");
        for (const CXXBaseSpecifier& b : r->vbases())
        {
            const CXXRecordDecl* const v = b.getType()->getAsCXXRecordDecl()->getDefinition();
            fprintf(out, " %d:%lld", shape(v), (long long)l.getVBaseClassOffset(v).getQuantity());
        }
        fprintf(out, "\nO f");
        for (unsigned i = 0; i < l.getFieldCount(); i += 1)
        {
            fprintf(out, " %llu", (unsigned long long)l.getFieldOffset(i));
        }
        fprintf(out, "\n");
        return id;
    }

    bool VisitCXXRecordDecl(CXXRecordDecl* r)
    {
        if (r->isThisDeclarationADefinition() && r->isCompleteDefinition() && !r->isDependentContext() && !r->isInvalidDecl())
        {
            shape(r);
        }
        return true;
    }
};

struct Consumer : ASTConsumer
{
    void HandleTranslationUnit(ASTContext& c) override
    {
        Shapes(c).TraverseDecl(c.getTranslationUnitDecl());
        fclose(out);
    }
};

struct Action : PluginASTAction
{
    std::unique_ptr<ASTConsumer> CreateASTConsumer(CompilerInstance&, llvm::StringRef) override
    {
        const char* const path = getenv("X0_SHAPES");
        out = fopen(path != nullptr ? path : "/dev/null", "w");
        return std::make_unique<Consumer>();
    }
    bool ParseArgs(const CompilerInstance&, const std::vector<std::string>&) override { return true; }
    ActionType getActionType() override { return ReplaceAction; }
};
}

static FrontendPluginRegistry::Add<Action> registered("x0-shapes", "buster#6135 X0.4 class shapes");
