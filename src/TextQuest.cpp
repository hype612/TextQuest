#include "Core.h"
#include "GameSpecific/Game/TextQuestCore.h"
#include <cstdlib>
#include <exception>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>
#include <notcurses/notcurses.h>
#include "DualsenseInputHandler.h"
#include "Logger.h"
#include "NotcursesInputHandler.h"
#include "NotcursesRenderer.h"

// The smallest terminal that the HUD and the menus fit in.
constexpr int minColumns = 80;
constexpr int minRows = 24;

static void runGame() {
  notcurses_options ncopts{getenv("TERM"),
                           NCLOGLEVEL_SILENT,
                           0,
                           0,
                           0,
                           0,
                           NCOPTION_NO_CLEAR_BITMAPS |
                               NCOPTION_SUPPRESS_BANNERS};
  std::shared_ptr<notcurses> nc(notcurses_core_init(&ncopts, stdout),
                                notcurses_stop);
  auto renderer = std::make_unique<NotcursesRenderer>(nc);
  // dualsense is the input device; fall back to the keyboard if no
  // controller can be opened
  std::unique_ptr<IInputHandler> input;
  try {
    auto pad = std::make_unique<DualsenseInputHandler>();
    pad->Init();
    input = std::move(pad);
  } catch (const std::exception &e) {
    Logger::GetInstance()->log(
        std::string("dualsense unavailable, using keyboard: ") + e.what(),
        LogType::INPUT, LogLevel::WARNING);
    input = std::make_unique<NotcursesInputHandler>(nc);
  }
  GameEngine ge(std::move(renderer), std::move(input));
  const vec2i screen = ge.screenSize();
  if (screen.x < minColumns || screen.y < minRows) {
    const std::string msg =
        "terminal is too small: " + std::to_string(screen.x) + "x" +
        std::to_string(screen.y) + ", at least " + std::to_string(minColumns) +
        "x" + std::to_string(minRows) + " is needed";
    Logger::GetInstance()->log(msg, LogType::CORE, LogLevel::ERROR);
    throw std::runtime_error(msg);
  }
  // declared after ge, so it is destroyed first(presenters before UIManager)
  TextQuestCore game(ge);
  game.run();
}

int main() {
  // The engine is destroyed (restoring the terminal) before the handler
  // runs, so stderr is usable here.
  try {
    runGame();
  } catch (const std::exception &e) {
    std::cerr << "TextQuest: fatal error: " << e.what() << '\n';
    return EXIT_FAILURE;
  }
}
