#include "ConsoleUI.h"

#include <algorithm>
#include <cctype>
#include <charconv>
#include <cmath>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <system_error>

#include "Config.h"

namespace hammurabi {
namespace {

std::string trim(const std::string& text) {
  const auto isSpace = [](unsigned char ch) { return std::isspace(ch) != 0; };
  std::size_t begin = 0;
  while (begin < text.size() && isSpace(static_cast<unsigned char>(text[begin]))) {
    ++begin;
  }
  std::size_t end = text.size();
  while (end > begin && isSpace(static_cast<unsigned char>(text[end - 1]))) {
    --end;
  }
  return text.substr(begin, end - begin);
}

std::string toLowerAscii(std::string text) {
  for (char& ch : text) {
    ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
  }
  return text;
}

bool isQuitCommand(const std::string& text) {
  const std::string lowered = toLowerAscii(text);
  return lowered == "q" || lowered == "quit" || lowered == "exit" || lowered == "й" ||
         lowered == "выход" || text == "Й" || text == "Выход";
}

bool isYes(const std::string& text) {
  const std::string lowered = toLowerAscii(text);
  return lowered == "y" || lowered == "yes" || lowered == "д" || lowered == "да" ||
         text == "Д" || text == "Да";
}

bool isNo(const std::string& text) {
  const std::string lowered = toLowerAscii(text);
  return lowered == "n" || lowered == "no" || lowered == "н" || lowered == "нет" ||
         text == "Н" || text == "Нет";
}

bool parseInteger(const std::string& text, long long& value) {
  if (text.empty()) {
    return false;
  }
  const char* begin = text.data();
  const char* end = begin + text.size();
  if (*begin == '+') {
    ++begin;
    if (begin == end) {
      return false;
    }
  }
  long long result = 0;
  const auto parsed = std::from_chars(begin, end, result);
  if (parsed.ec != std::errc() || parsed.ptr != end) {
    return false;
  }
  value = result;
  return true;
}

std::string plural(long long count, const char* one, const char* few, const char* many) {
  const long long lastTwo = std::llabs(count) % 100;
  const long long lastOne = std::llabs(count) % 10;
  if (lastTwo >= 11 && lastTwo <= 14) {
    return many;
  }
  if (lastOne == 1) {
    return one;
  }
  if (lastOne >= 2 && lastOne <= 4) {
    return few;
  }
  return many;
}

bool isSingular(long long count) {
  const long long lastTwo = std::llabs(count) % 100;
  return lastTwo != 11 && std::llabs(count) % 10 == 1;
}

std::string bushels(long long count) { return plural(count, "бушель", "бушеля", "бушелей"); }

std::string bushelsAfterPo(long long count) {
  return plural(count, "бушелю", "бушеля", "бушелей");
}

std::string formatAmount(double value) {
  const double rounded = std::round(value);
  if (std::fabs(value - rounded) < 1e-9) {
    return std::to_string(static_cast<long long>(rounded));
  }
  std::ostringstream out;
  out.setf(std::ios::fixed);
  out.precision(1);
  out << value;
  return out.str();
}

long long roundedAmount(double value) { return static_cast<long long>(std::llround(value)); }

std::string formatPercent(double value) {
  std::ostringstream out;
  out.setf(std::ios::fixed);
  out.precision(1);
  out << value;
  return out.str();
}

}

ConsoleUI::ConsoleUI(std::istream& input, std::ostream& output)
    : input_(input), output_(output) {}

void ConsoleUI::printWelcome() {
  output_ << "\n=== Хаммурапи - Правитель Египта ===\n"
          << "Вы правите древним городом десять лет. Распоряжайтесь землёй,\n"
          << "пшеницей и людьми так, чтобы народ не погиб от голода.\n";
}

bool ConsoleUI::askResume(const GameState& state) {
  output_ << "\nНайдено сохранение: год " << state.year << ", население " << state.population
          << " " << plural(state.population, "человек", "человека", "человек") << ", "
          << state.acres << " " << plural(state.acres, "акр", "акра", "акров") << " земли.\n";
  for (;;) {
    output_ << "Продолжить предыдущую игру? [Y/n]: ";
    output_.flush();
    std::string line;
    const ReadStatus status = readLine(line);
    if (status != ReadStatus::Ok) {
      return false;
    }
    const std::string answer = trim(line);
    if (answer.empty() || isYes(answer)) {
      return true;
    }
    if (isNo(answer)) {
      return false;
    }
    output_ << "Ответьте y (да) или n (нет).\n";
  }
}

void ConsoleUI::printReport(const GameState& state) {
  output_ << "\nМой повелитель, соизволь поведать тебе в году " << state.year
          << " твоего высочайшего правления.\n\n";

  const YearSummary& previous = state.previousYear;
  if (previous.valid) {
    if (previous.deaths > 0 && previous.arrivals > 0) {
      output_ << previous.deaths << " "
              << plural(previous.deaths, "человек", "человека", "человек") << " "
              << (isSingular(previous.deaths) ? "умер" : "умерли") << " с голоду, и "
              << previous.arrivals << " "
              << plural(previous.arrivals, "человек", "человека", "человек") << " "
              << (isSingular(previous.arrivals) ? "прибыл" : "прибыли")
              << " в наш великий город.\n";
    } else if (previous.deaths > 0) {
      output_ << previous.deaths << " "
              << plural(previous.deaths, "человек", "человека", "человек") << " "
              << (isSingular(previous.deaths) ? "умер" : "умерли") << " с голоду.\n";
    } else if (previous.arrivals > 0) {
      output_ << previous.arrivals << " "
              << plural(previous.arrivals, "человек", "человека", "человек") << " "
              << (isSingular(previous.arrivals) ? "прибыл" : "прибыли")
              << " в наш великий город.\n";
    }
    if (previous.plague) {
      output_ << "Чума уничтожила половину населения.\n";
    }
    output_ << "Мы собрали " << formatAmount(previous.harvested) << " "
            << bushels(roundedAmount(previous.harvested)) << " пшеницы, по "
            << previous.yieldPerAcre << " " << bushelsAfterPo(previous.yieldPerAcre)
            << " с акра.\n";
    output_ << "Крысы истребили " << formatAmount(previous.rats) << " "
            << bushels(roundedAmount(previous.rats)) << " пшеницы.\n\n";
  }

  output_ << "Население города сейчас составляет " << state.population << " "
          << plural(state.population, "человек", "человека", "человек") << ".\n";

  output_ << "В амбарах сейчас " << formatAmount(state.grain) << " "
          << bushels(roundedAmount(state.grain)) << " пшеницы.\n";

  output_ << "Город сейчас занимает " << state.acres << " "
          << plural(state.acres, "акр", "акра", "акров") << ".\n";

  output_ << "1 акр земли стоит сейчас " << state.landPrice << " "
          << bushels(state.landPrice) << ".\n";
}

bool ConsoleUI::askRoundAction(const GameState& state) {
  (void)state;
  for (;;) {
    output_ << "\nНажмите Enter, чтобы продолжить, или введите q, чтобы сохранить и выйти: ";
    output_.flush();
    std::string line;
    const ReadStatus status = readLine(line);
    if (status != ReadStatus::Ok) {
      return false;
    }
    const std::string answer = trim(line);
    if (answer.empty()) {
      return true;
    }
    if (isQuitCommand(answer)) {
      return false;
    }
    output_ << "Введите Enter для продолжения или q для выхода.\n";
  }
}

bool ConsoleUI::readDecision(const GameState& state, rules::RoundDecision& decision) {
  (void)state;
  output_ << "\nЧто пожелает повелитель?\n";

  int value = 0;
  if (readInteger("Сколько акров земли повелеваешь купить? ", 0, config::kMaxInputValue,
                  value) != ReadStatus::Ok) {
    return false;
  }
  decision.buyAcres = value;

  if (readInteger("Сколько акров земли повелеваешь продать? ", 0, config::kMaxInputValue,
                  value) != ReadStatus::Ok) {
    return false;
  }
  decision.sellAcres = value;

  if (readInteger("Сколько бушелей пшеницы повелеваешь съесть? ", 0, config::kMaxInputValue,
                  value) != ReadStatus::Ok) {
    return false;
  }
  decision.food = value;

  if (readInteger("Сколько акров земли повелеваешь засеять? ", 0, config::kMaxInputValue,
                  value) != ReadStatus::Ok) {
    return false;
  }
  decision.plantAcres = value;
  return true;
}

void ConsoleUI::printDecisionRejected(const GameState& state, const std::string& reason) {
  output_ << "\nО, повелитель, пощади нас! У нас только " << state.population << " "
          << plural(state.population, "человек", "человека", "человек") << ", "
          << formatAmount(state.grain) << " " << bushels(roundedAmount(state.grain))
          << " пшеницы и " << state.acres << " "
          << plural(state.acres, "акр", "акра", "акров") << " земли!\n";
  if (!reason.empty()) {
    output_ << reason << '\n';
  }
}

void ConsoleUI::printFamineLoss(const GameState& state, const rules::YearOutcome& outcome) {
  (void)state;
  output_ << "\nО, великий Хаммурапи! " << outcome.starved << " "
          << plural(outcome.starved, "человек", "человека", "человек") << " "
          << (isSingular(outcome.starved) ? "умер" : "умерли")
          << " с голоду за один год - это больше 45 % населения.\n"
          << "Народ не простил такого правления и изгнал вас из города.\n";
}

void ConsoleUI::printCityGone(const GameState& state) {
  (void)state;
  output_ << "\nВсе жители города погибли. Ваше правление окончено.\n";
}

void ConsoleUI::printFinalScore(const rules::Score& score) {
  output_ << "\nИтоги вашего десятилетнего правления:\n\n"
          << "  P - среднегодовой процент умерших от голода: " << formatPercent(score.starvedPercent)
          << " %\n"
          << "  L - акров земли на одного жителя: " << formatPercent(score.acresPerCitizen)
          << "\n\n"
          << "Оценка: " << score.verdict << "\n"
          << "\"" << score.comment << "\"\n";
}

void ConsoleUI::printSaved(const std::string& path) {
  output_ << "\nПрогресс сохранён в файле: " << path << "\n";
}

void ConsoleUI::printSaveFailed(const std::string& error) {
  output_ << "\nНе удалось сохранить игру: " << error << "\n";
}

ConsoleUI::ReadStatus ConsoleUI::readLine(std::string& line) {
  if (!std::getline(input_, line)) {
    input_.clear();
    return ReadStatus::EndOfInput;
  }
  return ReadStatus::Ok;
}

ConsoleUI::ReadStatus ConsoleUI::readInteger(const std::string& prompt, long long minValue,
                                             long long maxValue, int& value) {
  for (;;) {
    output_ << prompt;
    output_.flush();

    std::string line;
    const ReadStatus status = readLine(line);
    if (status != ReadStatus::Ok) {
      return status;
    }

    const std::string answer = trim(line);
    if (isQuitCommand(answer)) {
      return ReadStatus::Exit;
    }
    if (answer.empty()) {
      output_ << "Пожалуйста, введите целое число.\n";
      continue;
    }

    long long parsed = 0;
    if (!parseInteger(answer, parsed)) {
      output_ << "Пожалуйста, введите целое число.\n";
      continue;
    }
    if (parsed < minValue || parsed > maxValue) {
      output_ << "Число должно быть от " << minValue << " до " << maxValue << ".\n";
      continue;
    }

    value = static_cast<int>(parsed);
    return ReadStatus::Ok;
  }
}

}
