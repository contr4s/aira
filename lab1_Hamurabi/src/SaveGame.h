#pragma once

#include <string>

#include "GameState.h"

namespace hammurabi {

enum class LoadStatus {
  Ok,
  NotFound,
  CannotOpen,
  Corrupt,
  VersionMismatch,
};

struct LoadResult {
  LoadStatus status = LoadStatus::NotFound;
  std::string detail;
};

bool saveGame(const GameState& state, const std::string& path, std::string& error);

LoadResult loadGame(GameState& state, const std::string& path);

bool removeSave(const std::string& path);

}
