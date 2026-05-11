#include <iostream>
#include <memory>
#include <string>
#include <vector>

#include "clang/AST/ASTConsumer.h"
#include "clang/AST/ASTContext.h"
#include "clang/Frontend/CompilerInstance.h"
#include "clang/Frontend/FrontendAction.h"
#include "clang/Tooling/CommonOptionsParser.h"
#include "clang/Tooling/Tooling.h"
#include "llvm/Support/CommandLine.h"
#include "llvm/Support/raw_ostream.h"

#include "ContextAnalyzer.h"
#include "ConversionVisitor.h"
#include "FixSuggester.h"
#include "RiskScorer.h"

using namespace clang;
using namespace clang::tooling;

static llvm::cl::OptionCategory ConversionAnalyzerCategory(
    "conversion-analyzer options");

static const char *contextLabel(ConversionContext c) {
    switch (c) {
    case ConversionContext::ArraySubscript:
        return "Array subscript";
    case ConversionContext::LoopBound:
        return "Loop bound";
    case ConversionContext::Comparison:
        return "Comparison";
    case ConversionContext::APIBoundary:
        return "API boundary (function argument)";
    case ConversionContext::Arithmetic:
        return "Arithmetic expression";
    case ConversionContext::LoggingOrPrint:
        return "Logging or print call";
    case ConversionContext::SwitchStatement:
        return "Switch statement";
    case ConversionContext::Unknown:
    default:
        return "Unknown";
    }
}

static const char *categoryLabel(ConversionCategory c) {
    switch (c) {
    case ConversionCategory::Narrowing:
        return "narrowing conversion";
    case ConversionCategory::SignChange:
        return "sign change";
    case ConversionCategory::FloatToInt:
        return "float-to-integer truncation";
    case ConversionCategory::EnumToInt:
        return "enum-to-integer";
    case ConversionCategory::None:
    default:
        return "implicit conversion";
    }
}

// One-or-two-sentence "Issue" line, fully determined by context. The
// wording mirrors the rationale section of the PRD so the rationale is
// surfaced to the user at the point of the warning.
static std::string issueDescription(const ConversionRecord &r) {
    switch (r.Context) {
    case ConversionContext::ArraySubscript:
        return "An out-of-range or sign-flipped index here accesses memory "
               "outside the array, which is undefined behavior and a "
               "common source of crashes and security vulnerabilities.";
    case ConversionContext::LoopBound:
        return "A wrong bound here can change how many iterations the loop "
               "runs, causing off-by-one errors, missed elements, or "
               "infinite loops.";
    case ConversionContext::Comparison:
        return "Mixed signedness or a truncated value in a comparison can "
               "make the branch take the wrong direction even when the "
               "source values look obviously correct.";
    case ConversionContext::APIBoundary:
        return "A narrowed argument propagates a corrupted value into the "
               "called function, where the loss of information becomes "
               "much harder to trace back to this call site.";
    case ConversionContext::SwitchStatement:
        return "Casting an enum to int before the switch discards the "
               "compiler's exhaustiveness check, so newly added "
               "enumerators can silently fall through unhandled.";
    case ConversionContext::Arithmetic:
        return "A silent narrowing or sign flip inside an arithmetic "
               "expression poisons the result without any obvious "
               "symptom at the conversion site.";
    case ConversionContext::LoggingOrPrint:
        return "The value is only used for output, so the conversion is "
               "unlikely to affect program behavior, but it may still "
               "produce misleading logs.";
    case ConversionContext::Unknown:
    default:
        return "An implicit conversion is happening here; verify that the "
               "value always fits in the destination type.";
    }
}

// PRD: "CRITICAL for scores 9 and 10, HIGH for scores 7 and 8, MEDIUM for
// scores 5 and 6."
static const char *riskLabel(int s) {
    if (s >= 9)
        return "CRITICAL";
    if (s >= 7)
        return "HIGH";
    if (s >= 5)
        return "MEDIUM";
    return "LOW";
}

class ConversionASTConsumer : public ASTConsumer {
  public:
    explicit ConversionASTConsumer(ASTContext *C) : Visitor(C) {}

    void HandleTranslationUnit(ASTContext &Context) override {
        // Stage 1: collection.
        Visitor.TraverseDecl(Context.getTranslationUnitDecl());

        auto &records = Visitor.getRecords();

        // Stage 2: context analysis.
        ContextAnalyzer ctxAnalyzer(Context);
        ctxAnalyzer.analyzeAll(records);

        // Stage 3: risk scoring.
        RiskScorer scorer;
        scorer.scoreAll(records);

        // Stage 4a: filter to high-risk records (score >= 5 per the PRD).
        std::vector<ConversionRecord> highRisk;
        highRisk.reserve(records.size());
        for (const auto &r : records) {
            if (r.Score >= 5) {
                highRisk.push_back(r);
            }
        }

        // Stage 4b: attach fix suggestions to the survivors only.
        FixSuggester suggester;
        suggester.suggestAll(highRisk);

        // Stage 4c: format report. Each record produces exactly six lines
        // followed by a blank separator, matching the PRD's OUTPUT FORMAT.
        for (const auto &r : highRisk) {
            std::cout << riskLabel(r.Score) << " (" << r.Score << "/10)\n";
            std::cout << r.FileName << ":" << r.Line << ":" << r.Column
                      << "\n";
            std::cout << r.SourceType << " -> " << r.DestType << " ("
                      << categoryLabel(r.Category) << ")\n";
            std::cout << "Context: " << contextLabel(r.Context) << "\n";
            std::cout << "Issue: " << issueDescription(r) << "\n";
            std::cout << "Fix: " << r.FixSuggestion << "\n";
            std::cout << "\n";
        }

        // PRD: "the tool prints a summary line stating the total number of
        // implicit conversions found and how many were high-risk."
        std::cout << "Summary: " << records.size()
                  << " implicit conversion(s) found, " << highRisk.size()
                  << " high-risk." << std::endl;
    }

  private:
    ConversionVisitor Visitor;
};

class ConversionFrontendAction : public ASTFrontendAction {
  public:
    std::unique_ptr<ASTConsumer>
    CreateASTConsumer(CompilerInstance &CI, llvm::StringRef) override {
        return std::make_unique<ConversionASTConsumer>(&CI.getASTContext());
    }
};

int main(int argc, const char **argv) {
    auto expectedParser =
        CommonOptionsParser::create(argc, argv, ConversionAnalyzerCategory);
    if (!expectedParser) {
        llvm::errs() << expectedParser.takeError();
        return 1;
    }

    CommonOptionsParser &options = expectedParser.get();
    ClangTool tool(options.getCompilations(), options.getSourcePathList());
    return tool.run(
        newFrontendActionFactory<ConversionFrontendAction>().get());
}
