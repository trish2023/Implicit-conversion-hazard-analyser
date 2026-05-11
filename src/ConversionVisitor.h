#pragma once

#include <string>
#include <vector>

#include "clang/AST/ASTContext.h"
#include "clang/AST/Expr.h"
#include "clang/AST/RecursiveASTVisitor.h"
#include "clang/AST/Type.h"
#include "clang/Basic/OperationKinds.h"

// The categories of implicit conversions the tool reasons about. Everything
// else is intentionally ignored (it is recorded but flagged as ::None so it
// drops out at the scoring stage). The PRD explicitly names these four
// categories under "CONVERSION CATEGORIES".
enum class ConversionCategory {
    None,
    Narrowing,
    SignChange,
    FloatToInt,
    EnumToInt
};

// The surrounding-code situations the tool distinguishes. Order matches the
// enum in the PRD under "DATA STRUCTURES".
enum class ConversionContext {
    Unknown,
    ArraySubscript,
    LoopBound,
    Comparison,
    APIBoundary,
    Arithmetic,
    LoggingOrPrint,
    SwitchStatement
};

// A single implicit conversion discovered in the AST, threaded through the
// four pipeline stages: collection -> context analysis -> risk scoring ->
// reporting. Fields beyond those listed in the PRD (Node, Category) are
// internal bookkeeping needed by later stages and never appear in the report.
struct ConversionRecord {
    std::string SourceType;
    std::string DestType;
    clang::CastKind Kind = clang::CK_NoOp;
    std::string FileName;
    unsigned int Line = 0;
    unsigned int Column = 0;
    ConversionContext Context = ConversionContext::Unknown;
    int Score = 0;
    std::string FixSuggestion;

    const clang::Expr *Node = nullptr;
    ConversionCategory Category = ConversionCategory::None;
};

// Walks the AST and collects every implicit conversion that falls into one
// of the four categories the tool cares about. Nested ImplicitCastExpr nodes
// are visited independently because RecursiveASTVisitor traverses each child
// after VisitImplicitCastExpr returns true.
class ConversionVisitor
    : public clang::RecursiveASTVisitor<ConversionVisitor> {
  public:
    explicit ConversionVisitor(clang::ASTContext *Context);

    bool VisitImplicitCastExpr(clang::ImplicitCastExpr *E);

    std::vector<ConversionRecord> &getRecords() { return Records; }
    const std::vector<ConversionRecord> &getRecords() const { return Records; }

    // Public so the test files and downstream stages can re-derive the
    // category from a record without re-walking the AST.
    ConversionCategory categorize(clang::QualType Src,
                                  clang::QualType Dst) const;

  private:
    clang::ASTContext *Context;
    std::vector<ConversionRecord> Records;
};
