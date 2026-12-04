#include <iostream>
#include <string>

#include "ConsoleUI.h"
#include "Game.h"
#include "GameState.h"
#include "SaveGame.h"
#include <windows.h>

namespace {

void pauseBeforeExit() {
  std::cout << "\nНажмите Enter, чтобы закрыть окно...";
  std::cout.flush();
  std::string ignored;
  std::getline(std::cin, ignored);
}

struct Options {
  std::string savePath = "hammurabi_save.txt";
  bool help = false;
};

void printUsage(std::ostream& output, const char* program) {
  output << "Использование: " << program << " [--save <файл>] [--help]\n"
         << "  --save <файл>  путь к файлу сохранения (по умолчанию "
         << "hammurabi_save.txt" << ")\n"
         << "  --help         показать эту справку\n";
}

bool parseOptions(int argc, char** argv, Options& options, std::string& error) {
  for (int index = 1; index < argc; ++index) {
    const std::string argument = argv[index];
    if (argument == "--help" || argument == "-h") {
      options.help = true;
    } else if (argument == "--save") {
      if (index + 1 >= argc) {
        error = "после --save нужно указать путь к файлу";
        return false;
      }
      options.savePath = argv[++index];
    } else if (argument.rfind("--save=", 0) == 0) {
      options.savePath = argument.substr(7);
    } else {
      error = "неизвестный аргумент: " + argument;
      return false;
    }
  }

  if (options.savePath.empty()) {
    error = "путь к файлу сохранения не может быть пустым";
    return false;
  }
  return true;
}

void setupConsole() {
  SetConsoleOutputCP(CP_UTF8);
  SetConsoleCP(CP_UTF8);
}

void reportLoadProblem(const hammurabi::LoadResult& result) {
  switch (result.status) {
    case hammurabi::LoadStatus::VersionMismatch:
      std::cout << "\nФайл сохранения создан другой версией игры. Начнём новую игру.\n";
      break;
    case hammurabi::LoadStatus::CannotOpen:
    case hammurabi::LoadStatus::Corrupt:
      std::cout << "\nНе удалось загрузить сохранение";
      if (!result.detail.empty()) {
        std::cout << ": " << result.detail;
      }
      std::cout << ". Начнём новую игру.\n";
      break;
    case hammurabi::LoadStatus::Ok:
    case hammurabi::LoadStatus::NotFound:
      break;
  }
}

}

int main(int argc, char** argv) {
  setupConsole();

  Options options;
  std::string error;
  if (!parseOptions(argc, argv, options, error)) {
    std::cerr << error << '\n';
    printUsage(std::cerr, argv[0]);
    return 2;
  }
  if (options.help) {
    printUsage(std::cout, argv[0]);
    return 0;
  }

  hammurabi::ConsoleUI ui(std::cin, std::cout);
  hammurabi::GameState state = hammurabi::makeNewGame();

  ui.printWelcome();

  bool startFresh = false;
  const hammurabi::LoadResult loaded = hammurabi::loadGame(state, options.savePath);
  if (loaded.status == hammurabi::LoadStatus::Ok) {
    if (!ui.askResume(state)) {
      startFresh = true;
    }
  } else {
    reportLoadProblem(loaded);
    if (loaded.status != hammurabi::LoadStatus::NotFound) {
      startFresh = true;
    }
  }

  if (startFresh) {
    state = hammurabi::makeNewGame();
    hammurabi::removeSave(options.savePath);
  }

  hammurabi::Game game(state, ui, options.savePath);
  const int result = game.run();
  pauseBeforeExit();
  return result;
}
