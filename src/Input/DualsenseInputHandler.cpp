#include "DualsenseInputHandler.h"
#include "EntityAction.h"
#include <array>
#include <cstdint>
#include <cstring>
#include <fcntl.h>
#include <libevdev/libevdev.h>
#include <libudev.h>
#include <linux/input-event-codes.h>
#include <stdexcept>
#include <unistd.h>

void DualsenseInputHandler::Init() {
  _dualsense_devs = {nullptr, nullptr, nullptr};
  size_t ds_idx = 0;
  udev *dualsense_udev = udev_new();
  if (!dualsense_udev) {
    throw(std::runtime_error("failed to create udev"));
  }
  udev_enumerate *query = udev_enumerate_new(dualsense_udev);
  if (!query) {
    udev_unref(dualsense_udev);
    throw(std::runtime_error("failed to create udev_enumerate"));
  }
  udev_enumerate_add_match_subsystem(query, "input");

  if (udev_enumerate_scan_devices(query) < 0) {
    udev_enumerate_unref(query);
    udev_unref(dualsense_udev);
    throw(std::runtime_error("something fed up on scan_devices"));
  } else {
    udev_list_entry *entry = udev_enumerate_get_list_entry(query);
    udev_list_entry_foreach(entry, udev_enumerate_get_list_entry(query)) {
      udev_device *dev = udev_device_new_from_syspath(
          dualsense_udev, udev_list_entry_get_name(entry));
      const char *devnode = udev_device_get_devnode(dev);
      if (!devnode) {
        udev_device_unref(dev);
        continue;
      }

      // check if it is the mouse or the js
      const char *dev_name = udev_device_get_sysname(dev);
      if (!dev_name || strncmp(dev_name, "event", 5) != 0) {
        udev_device_unref(dev);
        continue;
      }

      udev_device *prnt =
          udev_device_get_parent_with_subsystem_devtype(dev, "input", nullptr);
      if (!prnt) {
        udev_device_unref(dev);
        continue;
      }

      const char *dev_vendor = udev_device_get_sysattr_value(prnt, "id/vendor");
      const char *dev_product =
          udev_device_get_sysattr_value(prnt, "id/product");
      if (!dev_vendor || !dev_product) {
        udev_device_unref(dev);
        continue;
      }

      if (!strcmp(dev_vendor, _ds_vendor_id) &&
          !strcmp(dev_product, _ds_product_id)) {
        libevdev *in = capture_dualsense(devnode);
        if (in && ds_idx < 3) {
          _dualsense_devs[ds_idx] = in;
          ds_idx++;
        }
      }
      udev_device_unref(dev);
    }
  }

  // the device nodes are open, udev is not needed past this point
  udev_enumerate_unref(query);
  udev_unref(dualsense_udev);

  // actual query loop
  _gamepad = nullptr;
  for (size_t i = 0; i < 3; i++) {
    if (_dualsense_devs[i] == nullptr) {
      continue;
    }
    if (libevdev_has_event_code(_dualsense_devs[i], EV_KEY, BTN_SOUTH)) {
      _gamepad = _dualsense_devs[i];
      break;
    }
  }

  if (!_gamepad) {
    throw(std::runtime_error("gamepad not found"));
  }
  _ls_min_x = libevdev_get_abs_minimum(_gamepad, ABS_X);
  _ls_max_x = libevdev_get_abs_maximum(_gamepad, ABS_X);
  _ls_min_y = libevdev_get_abs_minimum(_gamepad, ABS_Y);
  _ls_max_y = libevdev_get_abs_maximum(_gamepad, ABS_Y);
  _rs_min_x = libevdev_get_abs_minimum(_gamepad, ABS_RX);
  _rs_max_x = libevdev_get_abs_maximum(_gamepad, ABS_RX);
}

void DualsenseInputHandler::ReceiveInput() {
  input_event e;
  _pressedThisFrame.clear();
  while (0 == libevdev_next_event(_gamepad, LIBEVDEV_READ_FLAG_NORMAL, &e)) {
    query_facebuttons(e);
    query_dpadbuttons(e);
    query_trigs_and_shoulders(e);
    query_analogs(e);
  }
}

// Records the keyboard keys that a button stands for. Press only, so a button
// held across two menus counts in the first one alone.
void DualsenseInputHandler::query_facebuttons(const input_event &e) {
  if (e.type != EV_KEY || e.value != 1) {
    return;
  }
  switch (e.code) {
  case BTN_NORTH: // triangle
    _pressedThisFrame.insert('1');
    break;
  case BTN_EAST: // circle
    _pressedThisFrame.insert('2');
    break;
  case BTN_SOUTH: // cross: third menu entry, or confirm on the end screen
    _pressedThisFrame.insert('3');
    _pressedThisFrame.insert('c'); // continue after a win
    _pressedThisFrame.insert('r'); // retry after a death
    break;
  case BTN_START: // options
    _pressedThisFrame.insert('x');
    break;
  }
}
void DualsenseInputHandler::query_dpadbuttons(const input_event &e) {
  if (e.type != EV_ABS) {
    return;
  }
  // dpad buttons - press
  if (e.code == ABS_HAT0Y && e.value == 1) {
    _mvmtKeyStates[static_cast<int>(EntityAction::BACKWARD)] = 1.f;
  }
  if (e.code == ABS_HAT0Y && e.value == -1) {
    _mvmtKeyStates[static_cast<int>(EntityAction::FORWARD)] = 1.f;
  }
  if (e.code == ABS_HAT0X && e.value == -1) {
    _mvmtKeyStates[static_cast<int>(EntityAction::STRAFE_LEFT)] = 1.f;
  }
  if (e.code == ABS_HAT0X && e.value == 1) {
    _mvmtKeyStates[static_cast<int>(EntityAction::STRAFE_RIGHT)] = 1.f;
  }

  // dpad buttons - release
  if (e.code == ABS_HAT0Y && e.value == 0) {
    _mvmtKeyStates[static_cast<int>(EntityAction::BACKWARD)] = 0.f;
    _mvmtKeyStates[static_cast<int>(EntityAction::FORWARD)] = 0.f;
  }
  if (e.code == ABS_HAT0X && e.value == 0) {
    _mvmtKeyStates[static_cast<int>(EntityAction::STRAFE_LEFT)] = 0.f;
    _mvmtKeyStates[static_cast<int>(EntityAction::STRAFE_RIGHT)] = 0.f;
  }
}
void DualsenseInputHandler::query_trigs_and_shoulders(const input_event &e) {
  // trigs and shuulders - press
  if (e.code == BTN_TL && e.value == 1) {
    _mvmtKeyStates[static_cast<int>(EntityAction::SHOOT)] = 1.f;
  }
  if (e.code == BTN_TR && e.value == 1) {
    _mvmtKeyStates[static_cast<int>(EntityAction::SHOOT)] = 1.f;
  }
  // trigs and shuulders - release
  if (e.code == BTN_TL && e.value == 0) {
    _mvmtKeyStates[static_cast<int>(EntityAction::SHOOT)] = 0.f;
  }
  if (e.code == BTN_TR && e.value == 0) {
    _mvmtKeyStates[static_cast<int>(EntityAction::SHOOT)] = 0.f;
  }
}
void DualsenseInputHandler::query_analogs(const input_event &e) {
  // codes are only unique per type: SYN_REPORT is code 0, same as ABS_X
  if (e.type != EV_ABS) {
    return;
  }
  if (e.code == ABS_X) {
    float x_axis_l = normalize_analog_input(ABS_X, e.value);
    if (x_axis_l > 0.f) {
      _mvmtKeyStates[static_cast<int>(EntityAction::STRAFE_RIGHT)] = x_axis_l;
      _mvmtKeyStates[static_cast<int>(EntityAction::STRAFE_LEFT)] = 0.f;
    } else {
      _mvmtKeyStates[static_cast<int>(EntityAction::STRAFE_RIGHT)] = 0.f;
      _mvmtKeyStates[static_cast<int>(EntityAction::STRAFE_LEFT)] = -x_axis_l;
    }
  }
  if (e.code == ABS_Y) {
    float y_axis_l = normalize_analog_input(ABS_Y, e.value);
    if (y_axis_l > 0.f) {
      _mvmtKeyStates[static_cast<int>(EntityAction::BACKWARD)] = y_axis_l;
      _mvmtKeyStates[static_cast<int>(EntityAction::FORWARD)] = 0.f;
    } else {
      _mvmtKeyStates[static_cast<int>(EntityAction::BACKWARD)] = 0.f;
      _mvmtKeyStates[static_cast<int>(EntityAction::FORWARD)] = -y_axis_l;
    }
  }
  if (e.code == ABS_RX) {
    float x_axis_r = normalize_analog_input(ABS_RX, e.value);
    if (x_axis_r > 0.f) {
      _mvmtKeyStates[static_cast<int>(EntityAction::TURN_RIGHT)] = x_axis_r;
      _mvmtKeyStates[static_cast<int>(EntityAction::TURN_LEFT)] = 0.f;
    } else {
      _mvmtKeyStates[static_cast<int>(EntityAction::TURN_RIGHT)] = 0.f;
      _mvmtKeyStates[static_cast<int>(EntityAction::TURN_LEFT)] = -x_axis_r;
    }
  }
}

float DualsenseInputHandler::normalize_analog_input(int axisCode,
                                                    int rawInput) {
  float out = 0.f;
  switch (axisCode) {
  case ABS_X:
    out = 2.f * (rawInput - _ls_min_x) / (_ls_max_x - _ls_min_x) - 1;
    break;
  case ABS_Y:
    // up is negative in evdev, query_analogs relies on that
    out = 2.f * (rawInput - _ls_min_y) / (_ls_max_y - _ls_min_y) - 1;
    break;
  case ABS_RX:
    out = 2.f * (rawInput - _rs_min_x) / (_rs_max_x - _rs_min_x) - 1;
    break;
  }

  if (out < 0.15f && out > -0.15f)
    return 0.f;
  return out;
}

float DualsenseInputHandler::keyDown(EntityAction dir) const {
  return _mvmtKeyStates[static_cast<int>(dir)];
}
// fallback way to query raw key states w/o
// routing through enums
bool DualsenseInputHandler::rawKeyPressed(uint32_t key) const {
  return _pressedThisFrame.contains(key);
}

// A stick or button that is still held reads as released until it sends its
// next event.
void DualsenseInputHandler::resetInputState() {
  _mvmtKeyStates.fill(0.f);
  _pressedThisFrame.clear();
}

DualsenseInputHandler::~DualsenseInputHandler() {
  // Cleanup
  for (size_t i = 0; i < 3; i++) {
    if (_dualsense_devs[i]) {
      close(libevdev_get_fd(_dualsense_devs[i]));
      libevdev_free(_dualsense_devs[i]);
    }
  }
}

libevdev *DualsenseInputHandler::capture_dualsense(const char *fpath) {
  int fd = open(fpath, O_RDONLY | O_NONBLOCK);
  libevdev *out = nullptr;
  if (libevdev_new_from_fd(fd, &out) == 0) {
    return out;
  } else {
    close(fd);
    return nullptr;
  }
}
