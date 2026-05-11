#include "RiskScorer.h"

// The exact scoring matrix from the PRD. Each branch below corresponds to
// one explicit rule in the document; the fall-through "all other" case
// returns 2 as the PRD specifies.
void RiskScorer::score(ConversionRecord &Record) const {
    using Cat = ConversionCategory;
    using Ctx = ConversionContext;

    const Cat c = Record.Category;
    const Ctx x = Record.Context;

    int s;

    if (x == Ctx::ArraySubscript && c == Cat::SignChange) {
        // "Sign change in array subscript context scores 10."
        s = 10;
    } else if (x == Ctx::ArraySubscript && c == Cat::Narrowing) {
        // "Narrowing conversion in array subscript context scores 10."
        s = 10;
    } else if (x == Ctx::LoopBound && c == Cat::FloatToInt) {
        // "Float-to-int conversion in a loop bound context scores 8."
        s = 8;
    } else if (x == Ctx::LoopBound && c == Cat::SignChange) {
        // "Sign change in a loop bound context scores 8."
        s = 8;
    } else if (x == Ctx::LoopBound && c == Cat::Narrowing) {
        // "Narrowing conversion in a loop bound context scores 7."
        s = 7;
    } else if (x == Ctx::Comparison && c == Cat::SignChange) {
        // "Sign change in a comparison context scores 6."
        s = 6;
    } else if (x == Ctx::Comparison && c == Cat::FloatToInt) {
        // "Float-to-int conversion in a comparison context scores 5."
        s = 5;
    } else if (x == Ctx::APIBoundary && c == Cat::Narrowing) {
        // "Narrowing conversion in an API boundary context ... scores 5."
        s = 5;
    } else if (x == Ctx::SwitchStatement && c == Cat::EnumToInt) {
        // "Enum to integer conversion in a switch context scores 5."
        s = 5;
    } else if (x == Ctx::Arithmetic &&
               (c == Cat::Narrowing || c == Cat::SignChange)) {
        // "Any narrowing or sign change in an arithmetic expression
        //  context scores 3."
        s = 3;
    } else if (x == Ctx::LoggingOrPrint && c == Cat::FloatToInt) {
        // "Float-to-int in a logging or print context scores 1."
        s = 1;
    } else {
        // "All other conversions not matching a specific rule score 2."
        s = 2;
    }

    Record.Score = s;
}

void RiskScorer::scoreAll(std::vector<ConversionRecord> &Records) const {
    for (auto &r : Records)
        score(r);
}
