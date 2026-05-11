#pragma once

#include <vector>

#include "ConversionVisitor.h"

// Implements the scoring matrix from the PRD's "RiskScorer" component
// description. Scores are integers in the range 1..10, with 5 as the
// reporting threshold and the high/critical bands defined by main.cpp.
class RiskScorer {
  public:
    void score(ConversionRecord &Record) const;
    void scoreAll(std::vector<ConversionRecord> &Records) const;
};
