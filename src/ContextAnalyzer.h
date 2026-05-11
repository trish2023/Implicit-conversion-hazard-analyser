#pragma once

#include <vector>

#include "ConversionVisitor.h"
#include "clang/AST/ASTContext.h"
#include "clang/AST/Expr.h"
#include "clang/AST/ExprCXX.h"

// Walks the parent chain of each ConversionRecord's AST node using
// ASTContext::getParents and assigns one of the ConversionContext enum
// values. A single conversion may sit inside several "interesting" parents
// at once (e.g. an array subscript inside a loop condition); a fixed
// priority order is used to pick the most dangerous one.
class ContextAnalyzer {
  public:
    explicit ContextAnalyzer(clang::ASTContext &Context);

    void analyze(ConversionRecord &Record);
    void analyzeAll(std::vector<ConversionRecord> &Records);

  private:
    clang::ASTContext &Context;

    // Inspects a CallExpr (including overloaded operator calls such as
    // operator<<) and decides whether it is a logging/printing API.
    bool isLoggingOrPrintCall(const clang::CallExpr *CE) const;

    static bool containsCaseInsensitive(const std::string &haystack,
                                        const char *needle);
};
