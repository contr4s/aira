#pragma once

#include <random>
#include <string>

#include "ConsoleUI.h"
#include "GameState.h"
#include "Rules.h"

namespace hammurabi {

class Game {
 public:
  Game(GameState state, ConsoleUI& ui, std::string savePath);

  int run();

 private:
  bool readValidDecision(rules::RoundDecision& decision);

  void autosave();
  void saveAndReport();

  GameState state_;
  std::mt19937 random_;
  ConsoleUI& ui_;
  std::string savePath_;
};

}
