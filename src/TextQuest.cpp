#include "Core.h"
#include "GameSpecific/Game/TextQuestCore.h"
#include <cstdlib>
#include <exception>
#include <iostream>
#include <notcurses/notcurses.h>
#include "NotcursesInputHandler.h"
#include "NotcursesRenderer.h"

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
  GameEngine ge(std::make_unique<NotcursesRenderer>(nc), std::make_unique<NotcursesInputHandler>(nc));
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
