#include "ContextAnalyzer.h"

#include <cctype>
#include <string>

#include "clang/AST/ASTTypeTraits.h"
#include "clang/AST/Decl.h"
#include "clang/AST/ParentMapContext.h"
#include "clang/AST/Stmt.h"

using namespace clang;

ContextAnalyzer::ContextAnalyzer(ASTContext &Context) : Context(Context) {}

bool ContextAnalyzer::containsCaseInsensitive(const std::string &haystack,
                                              const char *needle) {
    if (!needle || !*needle)
        return false;
    const size_t nLen = std::char_traits<char>::length(needle);
    if (nLen > haystack.size())
        return false;
    for (size_t i = 0; i + nLen <= haystack.size(); ++i) {
        bool match = true;
        for (size_t j = 0; j < nLen; ++j) {
            unsigned char a = static_cast<unsigned char>(haystack[i + j]);
            unsigned char b = static_cast<unsigned char>(needle[j]);
            if (std::tolower(a) != std::tolower(b)) {
                match = false;
                break;
            }
        }
        if (match)
            return true;
    }
    return false;
}

bool ContextAnalyzer::isLoggingOrPrintCall(const CallExpr *CE) const {
    if (!CE)
        return false;
    const FunctionDecl *FD = CE->getDirectCallee();
    if (!FD)
        return false;

    const std::string name = FD->getNameAsString();

    // The explicit list from the PRD: printf family.
    if (name == "printf" || name == "fprintf" || name == "sprintf" ||
        name == "snprintf" || name == "vprintf" || name == "vfprintf" ||
        name == "vsprintf" || name == "vsnprintf" || name == "puts" ||
        name == "fputs" || name == "perror") {
        return true;
    }

    // C++ stream insertion: operator<< whose first parameter is some
    // basic_ostream specialization (covers std::cout, std::cerr, std::clog,
    // std::ostringstream, std::ofstream, ...). Plain integer << is excluded
    // because its first argument is a fundamental type, not a class.
    if (name == "operator<<" && CE->getNumArgs() >= 1) {
        QualType firstArg =
            CE->getArg(0)->getType().getNonReferenceType().getCanonicalType();
        const std::string typeName = firstArg.getAsString();
        if (typeName.find("basic_ostream") != std::string::npos ||
            typeName.find("ostream") != std::string::npos ||
            typeName.find("ofstream") != std::string::npos ||
            typeName.find("ostringstream") != std::string::npos) {
            return true;
        }
    }

    // PRD: "any function whose name contains log or print".
    if (containsCaseInsensitive(name, "log") ||
        containsCaseInsensitive(name, "print")) {
        return true;
    }

    return false;
}

void ContextAnalyzer::analyze(ConversionRecord &Record) {
    if (!Record.Node) {
        Record.Context = ConversionContext::Arithmetic;
        return;
    }

    // The PRD describes context detection as "walking up the parent chain".
    // Multiple ancestors can match (e.g. a comparison inside a for-loop
    // condition), so we collect every hit and resolve by priority at the
    // end. The priority order ranks contexts roughly by how much damage a
    // wrong value can do.
    bool inArraySubscript = false;
    bool inLoopBound = false;
    bool inComparison = false;
    bool inAPIBoundary = false;
    bool inLogging = false;
    bool inSwitchStmt = false;

    DynTypedNode currentNode = DynTypedNode::create<Stmt>(*Record.Node);

    // Hard cap on the walk so we cannot loop forever even if a future
    // Clang version reports a cycle in the parent map.
    for (int depth = 0; depth < 256; ++depth) {
        auto parents = Context.getParents(currentNode);
        if (parents.empty())
            break;

        const DynTypedNode &parent = parents[0];
        const Stmt *currentStmt = currentNode.get<Stmt>();

        if (const auto *FS = parent.get<ForStmt>()) {
            // PRD: only the condition or increment portion counts as a
            // loop bound. The init clause and the body do not.
            if (currentStmt &&
                (currentStmt == FS->getCond() || currentStmt == FS->getInc())) {
                inLoopBound = true;
            }
        } else if (const auto *WS = parent.get<WhileStmt>()) {
            if (currentStmt && currentStmt == WS->getCond()) {
                inLoopBound = true;
            }
        } else if (const auto *DS = parent.get<DoStmt>()) {
            if (currentStmt && currentStmt == DS->getCond()) {
                inLoopBound = true;
            }
        } else if (const auto *AS = parent.get<ArraySubscriptExpr>()) {
            if (currentStmt && currentStmt == AS->getIdx()) {
                inArraySubscript = true;
            }
        } else if (const auto *SS = parent.get<SwitchStmt>()) {
            if (currentStmt && currentStmt == SS->getCond()) {
                inSwitchStmt = true;
            }
        } else if (const auto *BO = parent.get<BinaryOperator>()) {
            if (BO->isComparisonOp()) {
                inComparison = true;
            }
        } else if (const auto *COCE =
                       parent.get<CXXOperatorCallExpr>()) {
            // Overloaded operators (operator<<, operator==, ...) are
            // CXXOperatorCallExpr, which also inherits from CallExpr.
            // Treat insertion into a stream as logging; everything else
            // that puts us in the argument list counts as an API boundary.
            bool isArg = false;
            for (unsigned i = 0; i < COCE->getNumArgs(); ++i) {
                if (COCE->getArg(i) == currentStmt) {
                    isArg = true;
                    break;
                }
            }
            if (isArg) {
                if (isLoggingOrPrintCall(COCE)) {
                    inLogging = true;
                } else {
                    inAPIBoundary = true;
                }
            }
        } else if (const auto *CE = parent.get<CallExpr>()) {
            // PRD: only the argument position, not the callee position,
            // makes a call into an API boundary.
            bool isArg = false;
            for (unsigned i = 0; i < CE->getNumArgs(); ++i) {
                if (CE->getArg(i) == currentStmt) {
                    isArg = true;
                    break;
                }
            }
            if (isArg) {
                if (isLoggingOrPrintCall(CE)) {
                    inLogging = true;
                } else {
                    inAPIBoundary = true;
                }
            }
        }

        currentNode = parent;
    }

    // Priority resolution. ArraySubscript and LoopBound are the most
    // dangerous contexts and override everything else. SwitchStatement is
    // ranked next because the loss is a missing exhaustiveness check.
    // Logging beats APIBoundary because a logging call also satisfies the
    // CallExpr-argument predicate and we want the more specific label.
    if (inArraySubscript)
        Record.Context = ConversionContext::ArraySubscript;
    else if (inLoopBound)
        Record.Context = ConversionContext::LoopBound;
    else if (inSwitchStmt)
        Record.Context = ConversionContext::SwitchStatement;
    else if (inLogging)
        Record.Context = ConversionContext::LoggingOrPrint;
    else if (inAPIBoundary)
        Record.Context = ConversionContext::APIBoundary;
    else if (inComparison)
        Record.Context = ConversionContext::Comparison;
    else
        Record.Context = ConversionContext::Arithmetic;
}

void ContextAnalyzer::analyzeAll(std::vector<ConversionRecord> &Records) {
    for (auto &r : Records)
        analyze(r);
}
