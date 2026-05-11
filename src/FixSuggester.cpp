#include "FixSuggester.h"

void FixSuggester::suggest(ConversionRecord &Record) const {
    using Cat = ConversionCategory;
    using Ctx = ConversionContext;

    const Cat c = Record.Category;
    const Ctx x = Record.Context;

    std::string fix;

    if (x == Ctx::ArraySubscript &&
        (c == Cat::SignChange || c == Cat::Narrowing)) {
        // PRD: "advises changing the index variable type to size_t or
        // adding an assertion that the value is non-negative before use."
        fix = "Change the index variable's declared type to size_t (or a "
              "type matching the array's index type), or insert "
              "assert(idx >= 0 && (size_t)idx < ARRAY_LEN) immediately "
              "before this subscript so a sign-flipped or out-of-range "
              "index fails loudly instead of corrupting memory.";
    } else if (x == Ctx::LoopBound && c == Cat::FloatToInt) {
        // PRD: "advises either changing the loop variable to float or
        // inserting an explicit static_cast to int around the bound."
        fix = "Either declare the loop counter as float/double to match the "
              "bound and iterate in floating point, or wrap the bound "
              "expression in an explicit static_cast<int>(bound) so the "
              "truncation toward zero is visible at this site and not "
              "silently changing the iteration count.";
    } else if (x == Ctx::LoopBound && c == Cat::SignChange) {
        fix = "Make the loop counter and the bound share the same "
              "signedness. Either redeclare the counter as the matching "
              "unsigned (or signed) type, or apply a static_cast at the "
              "comparison site after an explicit range check, so the "
              "loop cannot wrap around at zero.";
    } else if (x == Ctx::LoopBound && c == Cat::Narrowing) {
        fix = "Widen the loop counter to the bound's full type, or apply "
              "an explicit static_cast at this site only after verifying "
              "with a runtime check that the bound fits in the narrower "
              "type; otherwise the loop may terminate early or never.";
    } else if (x == Ctx::Comparison && c == Cat::SignChange) {
        // PRD: "advises casting both sides to a common signed type or
        // changing the unsigned variable declaration to signed."
        fix = "Cast both operands to a common signed type wide enough to "
              "hold either value before comparing, or change the unsigned "
              "variable's declaration to a signed type, so that negative "
              "values do not silently become very large positive ones.";
    } else if (x == Ctx::Comparison && c == Cat::FloatToInt) {
        fix = "Promote the integer operand to the floating type with an "
              "explicit static_cast<double>(...) before comparing, or "
              "compare against a static_cast<int> of the floating value "
              "with a documented epsilon, so the truncation in the "
              "comparison is intentional.";
    } else if (x == Ctx::APIBoundary && c == Cat::Narrowing) {
        // PRD: "advises changing the function parameter type to match the
        // wider type or inserting an explicit static_cast with a comment
        // explaining the intentional narrowing."
        fix = "Either widen the called function's parameter type to match "
              "the caller's type, or wrap this argument in an explicit "
              "static_cast to the parameter type together with a comment "
              "(or static_assert) documenting why the value is guaranteed "
              "to fit at this call site.";
    } else if (x == Ctx::SwitchStatement && c == Cat::EnumToInt) {
        // PRD: "advises adding a default case and using the enum type
        // directly in the switch rather than casting."
        fix = "Switch on the enum value directly without casting it to "
              "int, list every enumerator as an explicit case, and add a "
              "default: branch so unhandled enumerators are caught at "
              "compile time (via -Wswitch) and at runtime.";
    } else if (x == Ctx::Arithmetic &&
               (c == Cat::Narrowing || c == Cat::SignChange)) {
        fix = "Promote the operands to a common wider or matching-signed "
              "type before the arithmetic, or apply a static_cast at this "
              "conversion site with a comment explaining why the value is "
              "known to fit.";
    } else if (x == Ctx::LoggingOrPrint && c == Cat::FloatToInt) {
        fix = "Use the printf conversion specifier that matches the "
              "argument's actual type (for example %f for floating point) "
              "or, if integer output is intended, wrap the argument in an "
              "explicit static_cast<int>(...) so the truncation is "
              "obvious to the reader.";
    } else {
        // Reached only for the score==2 default bucket, which is filtered
        // out before suggestions are produced. Kept non-generic anyway so
        // any future caller still gets actionable advice.
        fix = "Replace this implicit conversion with an explicit "
              "static_cast at the conversion site and add a comment "
              "describing why the source value is guaranteed to fit in "
              "the destination type.";
    }

    Record.FixSuggestion = std::move(fix);
}

void FixSuggester::suggestAll(std::vector<ConversionRecord> &Records) const {
    for (auto &r : Records)
        suggest(r);
}
