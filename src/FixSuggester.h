#pragma once

#include <vector>

#include "ConversionVisitor.h"

// Produces a concrete, actionable fix string for each high-risk record.
// The suggestions are specialised per (category, context) combination so
// they never read like a generic "be careful" message.
class FixSuggester {
  public:
    void suggest(ConversionRecord &Record) const;
    void suggestAll(std::vector<ConversionRecord> &Records) const;
};
