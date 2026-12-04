#pragma once

#include "Config.h"

namespace hammurabi {

struct YearSummary {
  bool valid = false;
  int deaths = 0;
  int arrivals = 0;
  bool plague = false;
  int yieldPerAcre = 0;
  double harvested = 0.0;
  double rats = 0.0;
};

struct GameState {
  int year = 1;
  int population = config::kStartPopulation;
  double grain = config::kStartGrain;
  int acres = config::kStartAcres;

  int landPrice = 0;

  YearSummary previousYear;

  double starvedPercentSum = 0.0;
  int countedYears = 0;
};

inline GameState makeNewGame() { return GameState{}; }

}
