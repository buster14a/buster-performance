// sysuse FILE FLAG...: the names from headers outside of src/ that FILE itself uses, one a line
#define _GNU_SOURCE
#include <clang-c/Index.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static int is_system(CXSourceLocation at) { CXFile f; unsigned l; clang_getExpansionLocation(at, &f, &l, NULL, NULL); if (f == NULL) return 0; CXString s = clang_getFileName(f); const char* n = clang_getCString(s); int r = n[0] == '/' && strstr(n, "/src/") == NULL; clang_disposeString(s); return r; }
static void say(CXCursor c) { CXString s = clang_getCursorSpelling(c); const char* n = clang_getCString(s); if (n[0] && !strchr(n, ' ')) puts(n); clang_disposeString(s); }
static enum CXChildVisitResult visit(CXCursor c, CXCursor p, CXClientData d)
{
    (void)p; (void)d;
    if (!clang_Location_isFromMainFile(clang_getCursorLocation(c)) && clang_getCursorKind(c) != CXCursor_TranslationUnit) return CXChildVisit_Continue;
    enum CXCursorKind k = clang_getCursorKind(c);
    if (k == CXCursor_MacroExpansion || k == CXCursor_DeclRefExpr || k == CXCursor_TypeRef || k == CXCursor_MemberRefExpr || k == CXCursor_MemberRef)
    {
        CXCursor r = clang_getCursorReferenced(c);
        if (!clang_Cursor_isNull(r) && is_system(clang_getCursorLocation(r)))
        {
            if (k == CXCursor_MemberRefExpr || k == CXCursor_MemberRef) { r = clang_getCursorSemanticParent(r); }
            say(r);
        }
    }
    return CXChildVisit_Recurse;
}
int main(int argc, char** argv)
{
    CXIndex i = clang_createIndex(0, 1); CXTranslationUnit t = NULL;
    enum CXErrorCode e = clang_parseTranslationUnit2(i, argv[1], (const char* const*)argv + 2, argc - 2, NULL, 0, CXTranslationUnit_DetailedPreprocessingRecord, &t);
    if (e != CXError_Success) { fprintf(stderr, "can't parse %s\n", argv[1]); return 1; }
    clang_visitChildren(clang_getTranslationUnitCursor(t), visit, NULL);
    return 0;
}
