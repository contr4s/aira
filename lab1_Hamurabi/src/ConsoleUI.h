#pragma once

#include <iosfwd>
#include <istream>
#include <ostream>
#include <string>

#include "GameState.h"
#include "Rules.h"

namespace hammurabi {

class ConsoleUI {
 public:
  ConsoleUI(std::istream& input, std::ostream& output);

  void printWelcome();

  bool askResume(const GameState& state);

  void printReport(const GameState& state);

  bool askRoundAction(const GameState& state);

  bool readDecision(const GameState& state, rules::RoundDecision& decision);

  void printDecisionRejected(const GameState& state, const std::string& reason);

  void printFamineLoss(const GameState& state, const rules::YearOutcome& outcome);
  void printCityGone(const GameState& state);
  void printFinalScore(const rules::Score& score);

  void printSaved(const std::string& path);
  void printSaveFailed(const std::string& error);

 private:
  enum class ReadStatus { Ok, Exit, EndOfInput };

  ReadStatus readLine(std::string& line);
  ReadStatus readInteger(const std::string& prompt, long long minValue, long long maxValue,
                         int& value);

  std::istream& input_;
  std::ostream& output_;
};

}
