#include "SaveGame.h"

#include <charconv>
#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <map>
#include <sstream>
#include <system_error>

#include "Config.h"

namespace hammurabi {
namespace {

constexpr const char* kMagic = "HAMMURABI-SAVE";
constexpr int kVersion = 1;

bool parseInt(const std::string& text, int& value) {
  if (text.empty()) {
    return false;
  }
  int result = 0;
  const char* begin = text.data();
  const char* end = begin + text.size();
  const auto parsed = std::from_chars(begin, end, result);
  if (parsed.ec != std::errc() || parsed.ptr != end) {
    return false;
  }
  value = result;
  return true;
}

bool parseDouble(const std::string& text, double& value) {
  if (text.empty()) {
    return false;
  }
  char* end = nullptr;
  const double result = std::strtod(text.c_str(), &end);
  if (end == text.c_str() || *end != '\0' || !std::isfinite(result)) {
    return false;
  }
  value = result;
  return true;
}

bool parseBool(const std::string& text, bool& value) {
  if (text == "0") {
    value = false;
    return true;
  }
  if (text == "1") {
    value = true;
    return true;
  }
  return false;
}

const std::string* findField(const std::map<std::string, std::string>& fields,
                             const std::string& key) {
  const auto it = fields.find(key);
  return it == fields.end() ? nullptr : &it->second;
}

LoadResult corrupt(std::string detail) { return LoadResult{LoadStatus::Corrupt, std::move(detail)}; }

}

bool saveGame(const GameState& state, const std::string& path, std::string& error) {
  std::ostringstream data;
  data << kMagic << ' ' << kVersion << '\n';
  data << "year=" << state.year << '\n';
  data << "population=" << state.population << '\n';
  data << "grain=" << state.grain << '\n';
  data << "acres=" << state.acres << '\n';
  data << "landPrice=" << state.landPrice << '\n';
  data << "starvedPercentSum=" << state.starvedPercentSum << '\n';
  data << "countedYears=" << state.countedYears << '\n';
  data << "previousValid=" << (state.previousYear.valid ? 1 : 0) << '\n';
  data << "previousDeaths=" << state.previousYear.deaths << '\n';
  data << "previousArrivals=" << state.previousYear.arrivals << '\n';
  data << "previousPlague=" << (state.previousYear.plague ? 1 : 0) << '\n';
  data << "previousYield=" << state.previousYear.yieldPerAcre << '\n';
  data << "previousHarvested=" << state.previousYear.harvested << '\n';
  data << "previousRats=" << state.previousYear.rats << '\n';

  const std::string temporaryPath = path + ".tmp";
  {
    std::ofstream output(temporaryPath, std::ios::binary | std::ios::trunc);
    if (!output) {
      error = "не удалось открыть файл " + temporaryPath;
      return false;
    }
    output << data.str();
    output.flush();
    if (!output) {
      error = "не удалось записать файл " + temporaryPath;
      output.close();
      std::error_code cleanupCode;
      std::filesystem::remove(temporaryPath, cleanupCode);
      return false;
    }
  }

  std::error_code code;
  std::filesystem::remove(path, code);
  code.clear();
  std::filesystem::rename(temporaryPath, path, code);
  if (code) {
    std::error_code copyCode;
    std::filesystem::copy_file(temporaryPath, path,
                               std::filesystem::copy_options::overwrite_existing, copyCode);
    std::filesystem::remove(temporaryPath, copyCode);
    if (copyCode) {
      error = "не удалось заменить файл сохранения " + path;
      return false;
    }
  }
  return true;
}

LoadResult loadGame(GameState& state, const std::string& path) {
  std::error_code fileError;
  const bool exists = std::filesystem::exists(path, fileError);
  if (fileError) {
    return LoadResult{LoadStatus::CannotOpen, "не удалось проверить файл " + path};
  }
  if (!exists) {
    return LoadResult{LoadStatus::NotFound, {}};
  }

  std::ifstream input(path, std::ios::binary);
  if (!input) {
    return LoadResult{LoadStatus::CannotOpen, "не удалось открыть файл " + path};
  }

  std::string header;
  if (!std::getline(input, header)) {
    return corrupt("файл пуст");
  }
  {
    std::istringstream headerStream(header);
    std::string magic;
    int version = 0;
    headerStream >> magic >> version;
    if (magic != kMagic) {
      return corrupt("неизвестный формат файла сохранения");
    }
    if (version != kVersion) {
      return LoadResult{LoadStatus::VersionMismatch, "версия сохранения не поддерживается"};
    }
  }

  std::map<std::string, std::string> fields;
  std::string line;
  while (std::getline(input, line)) {
    if (!line.empty() && line.back() == '\r') {
      line.pop_back();
    }
    if (line.empty()) {
      continue;
    }
    const auto separator = line.find('=');
    if (separator == std::string::npos) {
      return corrupt("строка без разделителя: " + line);
    }
    fields[line.substr(0, separator)] = line.substr(separator + 1);
  }

  GameState loaded;
  int previousValid = 0;
  int previousPlague = 0;

  const auto readInt = [&fields](const char* key, int& value) -> bool {
    const std::string* text = findField(fields, key);
    return text != nullptr && parseInt(*text, value);
  };
  const auto readDouble = [&fields](const char* key, double& value) -> bool {
    const std::string* text = findField(fields, key);
    return text != nullptr && parseDouble(*text, value);
  };
  const auto readBool = [&fields](const char* key, int& value) -> bool {
    const std::string* text = findField(fields, key);
    if (text == nullptr) {
      return false;
    }
    bool parsed = false;
    if (!parseBool(*text, parsed)) {
      return false;
    }
    value = parsed ? 1 : 0;
    return true;
  };

  if (!readInt("year", loaded.year) || !readInt("population", loaded.population) ||
      !readDouble("grain", loaded.grain) || !readInt("acres", loaded.acres) ||
      !readInt("landPrice", loaded.landPrice) ||
      !readDouble("starvedPercentSum", loaded.starvedPercentSum) ||
      !readInt("countedYears", loaded.countedYears) ||
      !readBool("previousValid", previousValid) ||
      !readInt("previousDeaths", loaded.previousYear.deaths) ||
      !readInt("previousArrivals", loaded.previousYear.arrivals) ||
      !readBool("previousPlague", previousPlague) ||
      !readInt("previousYield", loaded.previousYear.yieldPerAcre) ||
      !readDouble("previousHarvested", loaded.previousYear.harvested) ||
      !readDouble("previousRats", loaded.previousYear.rats)) {
    return corrupt("не удалось прочитать одно из полей");
  }

  loaded.previousYear.valid = previousValid != 0;
  loaded.previousYear.plague = previousPlague != 0;

  const bool valuesValid =
      loaded.year >= 1 && loaded.year <= config::kTotalYears && loaded.population >= 0 &&
      loaded.grain >= -1e-6 && loaded.acres >= 0 && loaded.landPrice >= 0 &&
      loaded.landPrice <= config::kMaxLandPrice && loaded.starvedPercentSum >= 0.0 &&
      loaded.countedYears >= 0 && loaded.countedYears <= config::kTotalYears &&
      loaded.previousYear.deaths >= 0 && loaded.previousYear.arrivals >= 0 &&
      loaded.previousYear.yieldPerAcre >= 0 &&
      loaded.previousYear.yieldPerAcre <= config::kMaxYield &&
      loaded.previousYear.harvested >= 0.0 && loaded.previousYear.rats >= 0.0;
  if (!valuesValid) {
    return corrupt("значения в файле вне допустимых пределов");
  }

  state = loaded;
  return LoadResult{LoadStatus::Ok, {}};
}

bool removeSave(const std::string& path) {
  std::error_code code;
  std::filesystem::remove(path, code);
  return !code;
}

}
