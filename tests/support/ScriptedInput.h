// MI-használat: ez a fájl Claude Code segítségével készült.
// A hallgató felülvizsgálta és átdolgozta; sorszintű elkülönítés nem lehetséges. Lásd: szakdolgozat 3.13.
#ifndef TQ_TEST_SCRIPTEDINPUT_H
#define TQ_TEST_SCRIPTEDINPUT_H

#include "IInputHandler.h"
#include "EntityAction.h"
#include <array>
#include <functional>
#include <set>

// IInputHandler whose key state is set directly by the test. Tests change the
// state between ticks themselves.
class ScriptedInput : public IInputHandler {
public:
  void Init() override {}
  void ReceiveInput() override {
    ++receiveCount;
    if (onReceive)
      onReceive(receiveCount);
  }
  void resetInputState() override {
    ++resetCount;
    _down.fill(false);
    _raw.clear();
  }
  bool keyDown(EntityAction dir) const override {
    return _down[static_cast<size_t>(dir)];
  }
  bool rawKeyPressed(uint32_t key) const override { return _raw.contains(key); }

  void setKeyDown(EntityAction dir, bool down) {
    _down[static_cast<size_t>(dir)] = down;
  }
  void pressRaw(uint32_t key) { _raw.insert(key); }
  void releaseRaw(uint32_t key) { _raw.erase(key); }

  // How often the engine polled and reset the input.
  int receiveCount = 0;
  int resetCount = 0;
  // Called inside every ReceiveInput() with the poll number (1 for the first),
  // so a test can press keys on a chosen frame.
  std::function<void(int)> onReceive;

private:
  std::array<bool, entityActionCount> _down{}; 
  std::set<uint32_t> _raw;
};

#endif // TQ_TEST_SCRIPTEDINPUT_H
