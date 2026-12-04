#include "Rules.h"

#include <algorithm>
#include <cmath>
#include <random>
#include <utility>

#include "Config.h"

namespace hammurabi::rules {
namespace {

constexpr double kEpsilon = 1e-9;

int uniformInt(std::mt19937& engine, int minInclusive, int maxInclusive) {
  if (maxInclusive <= minInclusive) {
    return minInclusive;
  }
  std::uniform_int_distribution<int> distribution(minInclusive, maxInclusive);
  return distribution(engine);
}

double uniformUnit(std::mt19937& engine) {
  std::uniform_real_distribution<double> distribution(0.0, 1.0);
  return distribution(engine);
}

Validation reject(std::string reason) { return Validation{false, std::move(reason)}; }

}

Validation validateDecision(const GameState& state, const RoundDecision& decision) {
  if (decision.buyAcres < 0 || decision.sellAcres < 0 || decision.food < 0 ||
      decision.plantAcres < 0) {
    return reject("Количество не может быть отрицательным.");
  }

  if (decision.buyAcres > 0 && decision.sellAcres > 0) {
    return reject("Нельзя одновременно покупать и продавать землю.");
  }

  if (decision.sellAcres > state.acres) {
    return reject("У вас только " + std::to_string(state.acres) + " акров земли.");
  }

  const double purchaseCost = static_cast<double>(decision.buyAcres) * state.landPrice;
  if (purchaseCost > state.grain + kEpsilon) {
    return reject("У вас недостаточно пшеницы, чтобы купить столько земли.");
  }

  double grainLeft = state.grain - purchaseCost;
  grainLeft += static_cast<double>(decision.sellAcres) * state.landPrice;

  if (static_cast<double>(decision.food) > grainLeft + kEpsilon) {
    return reject("У вас недостаточно пшеницы, чтобы накормить народ.");
  }
  grainLeft -= static_cast<double>(decision.food);

  const double seedCost = static_cast<double>(decision.plantAcres) * config::kSeedPerAcre;
  if (seedCost > grainLeft + kEpsilon) {
    return reject("У вас недостаточно пшеницы на семена.");
  }

  const int acresAfterTrade = state.acres + decision.buyAcres - decision.sellAcres;
  if (decision.plantAcres > acresAfterTrade) {
    return reject("Вы не можете засеять больше " + std::to_string(acresAfterTrade) +
                  " акров земли.");
  }

  const int plantLimit = state.population * config::kMaxAcresPerCitizen;
  if (decision.plantAcres > plantLimit) {
    return reject("У вас не хватит людей, чтобы обработать столько земли: максимум " +
                  std::to_string(plantLimit) + " акров.");
  }

  return Validation{};
}

YearOutcome advanceYear(GameState& state, const RoundDecision& decision, std::mt19937& random) {
  YearOutcome outcome;

  const int populationAtStart = state.population;

  state.grain -= static_cast<double>(decision.buyAcres) * state.landPrice;
  state.acres += decision.buyAcres;
  state.grain += static_cast<double>(decision.sellAcres) * state.landPrice;
  state.acres -= decision.sellAcres;

  state.grain -= static_cast<double>(decision.food);
  state.grain -= static_cast<double>(decision.plantAcres) * config::kSeedPerAcre;
  if (state.grain < 0.0) {
    state.grain = 0.0;
  }

  outcome.yieldPerAcre = uniformInt(random, config::kMinYield, config::kMaxYield);
  outcome.harvested = static_cast<double>(outcome.yieldPerAcre) * decision.plantAcres;
  state.grain += outcome.harvested;

  const int maxRats = static_cast<int>(std::floor(state.grain * config::kRatShare));
  const int rats = maxRats > 0 ? uniformInt(random, 0, maxRats) : 0;
  outcome.rats = rats;
  state.grain -= rats;
  if (state.grain < 0.0) {
    state.grain = 0.0;
  }

  const int fedPeople =
      static_cast<int>(std::floor(static_cast<double>(decision.food) / config::kFoodPerCitizen));
  outcome.starved = std::max(0, populationAtStart - fedPeople);

  if (populationAtStart > 0) {
    state.starvedPercentSum += 100.0 * outcome.starved / populationAtStart;
    ++state.countedYears;
  }

  outcome.famineLost =
      static_cast<long long>(outcome.starved) * 100 > static_cast<long long>(populationAtStart) * 45;

  const double arrivalsRaw = outcome.starved / 2.0 +
                             (5.0 - outcome.yieldPerAcre) * state.grain /
                                 config::kArrivalBaseGrain +
                             1.0;
  int arrivals = static_cast<int>(std::floor(arrivalsRaw));
  arrivals = std::max(0, std::min(arrivals, config::kMaxArrivals));
  outcome.arrivals = arrivals;

  state.population = populationAtStart - outcome.starved + outcome.arrivals;
  if (state.population < 0) {
    state.population = 0;
  }

  outcome.plague = uniformUnit(random) < config::kPlagueChance;
  if (outcome.plague) {
    state.population /= 2;
  }

  state.previousYear.valid = true;
  state.previousYear.deaths = outcome.starved;
  state.previousYear.arrivals = outcome.arrivals;
  state.previousYear.plague = outcome.plague;
  state.previousYear.yieldPerAcre = outcome.yieldPerAcre;
  state.previousYear.harvested = outcome.harvested;
  state.previousYear.rats = outcome.rats;

  ++state.year;
  return outcome;
}

Score evaluate(const GameState& state) {
  Score score;
  score.starvedPercent =
      state.countedYears > 0 ? state.starvedPercentSum / state.countedYears : 0.0;
  score.acresPerCitizen =
      state.population > 0 ? static_cast<double>(state.acres) / state.population : 0.0;

  if (score.starvedPercent > 33.0 && score.acresPerCitizen < 7.0) {
    score.verdict = "Плохо";
    score.comment =
        "Из-за вашей некомпетентности в управлении народ устроил бунт и изгнал вас из города. "
        "Теперь вы вынуждены влачить жалкое существование в изгнании.";
  } else if (score.starvedPercent > 10.0 && score.acresPerCitizen < 9.0) {
    score.verdict = "Удовлетворительно";
    score.comment =
        "Вы правили железной рукой, подобно Нерону и Ивану Грозному. Народ вздохнул с "
        "облегчением, и никто больше не желает видеть вас правителем.";
  } else if (score.starvedPercent > 3.0 && score.acresPerCitizen < 10.0) {
    score.verdict = "Хорошо";
    score.comment =
        "Вы справились вполне неплохо; у вас, конечно, есть недоброжелатели, но многие хотели "
        "бы увидеть вас во главе города снова.";
  } else {
    score.verdict = "Отлично";
    score.comment =
        "Фантастика! Карл Великий, Дизраэли и Джефферсон вместе не справились бы лучше.";
  }

  return score;
}

}
