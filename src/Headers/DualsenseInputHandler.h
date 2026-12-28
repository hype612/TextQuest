#ifndef DUALSENSEINPUTHANDLER_H
#define DUALSENSEINPUTHANDLER_H

#include "IInputHandler.h"

#include "EntityAction.h"
#include <array>
#include <cstdint>
#include <fcntl.h>
#include <libevdev/libevdev.h>
#include <libudev.h>
#include <linux/input-event-codes.h>
#include <unistd.h>
#include <unordered_set>

class DualsenseInputHandler : public IInputHandler {
public:
  void Init() override;
  void ReceiveInput() override;
  float keyDown(EntityAction dir) const override;
  // fallback way to query raw key states w/o
  // routing through enums
  bool rawKeyPressed(uint32_t key) const override;
  void resetInputState() override;
  ~DualsenseInputHandler();

private:
  libevdev *capture_dualsense(const char *fpath);
  void query_facebuttons(const input_event &e);
  void query_dpadbuttons(const input_event &e);
  void query_trigs_and_shoulders(const input_event &e);
  void query_analogs(const input_event &e);

  float normalize_analog_input(int axisCode, int rawInput);

  libevdev *_gamepad = nullptr;
  std::array<float, entityActionCount> _mvmtKeyStates{};
  std::array<libevdev *, 3> _dualsense_devs{};

  // notcurses key ids (Unicode codepoints) of the buttons that went down during
  // the last ReceiveInput(), queried through rawKeyPressed
  std::unordered_set<uint32_t> _pressedThisFrame;

  // dualsense identifiers
  const char *_ds_vendor_id = "054c";
  const char *_ds_product_id = "0ce6";

  // analog abs info
  int _ls_min_x;
  int _ls_min_y;
  int _ls_max_x;
  int _ls_max_y;

  // we do not care about right stick y
  int _rs_min_x;
  int _rs_max_x;

  // deadzones
  int _ls_dz_x;
  int _ls_dz_y;
  int _rs_dz_x;
};

#endif // DUALSENSEINPUTHANDLER_H
