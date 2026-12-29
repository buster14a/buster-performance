// Read declaration signatures from an x86-64 Clang resource directory.
#include <clang-c/Index.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct
{
    const char* root;
    size_t length;
} Context;

static enum CXChildVisitResult visit(CXCursor cursor, CXCursor parent, CXClientData data)
{
    (void)parent;
    Context* context = data;
    const enum CXCursorKind kind = clang_getCursorKind(cursor);
    enum CXChildVisitResult action = CXChildVisit_Continue;
    if (kind == CXCursor_EnumDecl || kind == CXCursor_LinkageSpec || kind == CXCursor_UnexposedDecl)
    {
        action = CXChildVisit_Recurse;
    }
    else if (kind == CXCursor_FunctionDecl || kind == CXCursor_TypedefDecl ||
             kind == CXCursor_VarDecl || kind == CXCursor_EnumConstantDecl)
    {
        CXFile file;
        unsigned line = 0;
        clang_getSpellingLocation(clang_getCursorLocation(cursor), &file, &line, NULL, NULL);
        if (file)
        {
            CXString path = clang_getFileName(file);
            const char* source = clang_getCString(path);
            if (source && !strncmp(source, context->root, context->length) && source[context->length] == '/')
            {
                CXString name = clang_getCursorSpelling(cursor);
                const char* which = kind == CXCursor_FunctionDecl ? "function" : kind == CXCursor_TypedefDecl
                    ? "type" : kind == CXCursor_VarDecl ? "object" : "enum";
                const CXType type = kind == CXCursor_TypedefDecl ? clang_getTypedefDeclUnderlyingType(cursor) :
                                                                     clang_getCursorType(cursor);
                CXString signature = clang_getTypeSpelling(type);
                printf("%s\t%s\t%s:%u\t%s\n", clang_getCString(name), which, source + context->length + 1,
                    line, clang_getCString(signature));
                clang_disposeString(signature);
                clang_disposeString(name);
            }
            clang_disposeString(path);
        }
    }
    return action;
}

int main(int argc, char** argv)
{
    int status = 0;
    if (argc < 4)
    {
        status = 2;
    }
    else
    {
        CXIndex index = clang_createIndex(0, 0);
        CXTranslationUnit tu = clang_parseTranslationUnit(index, argv[2], (const char* const*)(argv + 3),
            argc - 3, NULL, 0, CXTranslationUnit_None);
        if (!tu)
        {
            status = 2;
        }
        else
        {
            Context context = { argv[1], strlen(argv[1]) };
            for (unsigned i = 0; i < clang_getNumDiagnostics(tu); ++i)
            {
                CXDiagnostic diag = clang_getDiagnostic(tu, i);
                if (clang_getDiagnosticSeverity(diag) >= CXDiagnostic_Error)
                {
                    CXString message = clang_formatDiagnostic(diag, clang_defaultDiagnosticDisplayOptions());
                    fprintf(stderr, "%s\n", clang_getCString(message));
                    clang_disposeString(message);
                    status = 1;
                }
                clang_disposeDiagnostic(diag);
            }
            if (!status)
            {
                puts("name\tkind\tsource\ttype");
                clang_visitChildren(clang_getTranslationUnitCursor(tu), visit, &context);
            }
            clang_disposeTranslationUnit(tu);
        }
        clang_disposeIndex(index);
    }
    return status || fflush(stdout) || ferror(stdout);
}
