#include "Game.h"

#include <random>
#include <utility>

#include "Config.h"
#include "SaveGame.h"

namespace hammurabi {

Game::Game(GameState state, ConsoleUI& ui, std::string savePath)
    : state_(state), random_(std::random_device{}()), ui_(ui), savePath_(std::move(savePath)) {}

int Game::run() {
  bool firstRound = true;

  while (state_.year <= config::kTotalYears) {
    if (!(firstRound && state_.landPrice > 0)) {
      std::uniform_int_distribution<int> price(config::kMinLandPrice, config::kMaxLandPrice);
      state_.landPrice = price(random_);
    }
    firstRound = false;

    autosave();
    ui_.printReport(state_);

    if (!ui_.askRoundAction(state_)) {
      saveAndReport();
      return 0;
    }

    rules::RoundDecision decision;
    if (!readValidDecision(decision)) {
      saveAndReport();
      return 0;
    }

    const rules::YearOutcome outcome = rules::advanceYear(state_, decision, random_);

    if (outcome.famineLost) {
      ui_.printFamineLoss(state_, outcome);
      removeSave(savePath_);
      return 0;
    }
    if (state_.population <= 0) {
      ui_.printCityGone(state_);
      removeSave(savePath_);
      return 0;
    }
  }

  ui_.printFinalScore(rules::evaluate(state_));
  removeSave(savePath_);
  return 0;
}

bool Game::readValidDecision(rules::RoundDecision& decision) {
  for (;;) {
    if (!ui_.readDecision(state_, decision)) {
      return false;
    }
    const rules::Validation validation = rules::validateDecision(state_, decision);
    if (validation.ok) {
      return true;
    }
    ui_.printDecisionRejected(state_, validation.reason);
  }
}

void Game::autosave() {
  std::string error;
  if (!saveGame(state_, savePath_, error)) {
    ui_.printSaveFailed(error);
  }
}

void Game::saveAndReport() {
  std::string error;
  if (saveGame(state_, savePath_, error)) {
    ui_.printSaved(savePath_);
  } else {
    ui_.printSaveFailed(error);
  }
}

}
