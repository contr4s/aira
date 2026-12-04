#pragma once

#include <random>
#include <string>

#include "GameState.h"

namespace hammurabi::rules {

struct RoundDecision {
  int buyAcres = 0;
  int sellAcres = 0;
  int food = 0;
  int plantAcres = 0;
};

struct Validation {
  bool ok = true;
  std::string reason;
};

Validation validateDecision(const GameState& state, const RoundDecision& decision);

struct YearOutcome {
  int yieldPerAcre = 0;
  double harvested = 0.0;
  double rats = 0.0;
  int starved = 0;
  int arrivals = 0;
  bool plague = false;
  bool famineLost = false;
};

YearOutcome advanceYear(GameState& state, const RoundDecision& decision, std::mt19937& random);

struct Score {
  double starvedPercent = 0.0;
  double acresPerCitizen = 0.0;
  std::string verdict;
  std::string comment;
};

Score evaluate(const GameState& state);

}
