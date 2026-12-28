// MI-használat: ennek a fájlnak egyes részei Claude Code segítségével készültek vagy módosultak.
// A hallgató felülvizsgálta és átdolgozta; sorszintű elkülönítés nem lehetséges. Lásd: szakdolgozat 3.13.
#include "UIManager.h"
#include "Logger.h"
#include "UIElement.h"
#include <utility>

UIManager::UIManager(IRenderer &renderer) : _renderer(renderer) {}

UIElementHandle UIManager::addElement(UIElement element) {
  UIElementHandle handle = _renderer.createOverlay(element.area(), element.modal());
  if (handle == -1) {
    Logger::GetInstance()->log("addElement: UIElement could not be created.",
                               LogType::RENDER, LogLevel::ERROR);
  } else {
    _elements.emplace(handle, std::move(element));
  }
  return handle;
}

void UIManager::removeElement(UIElementHandle handle) {
  if (_elements.contains(handle)) {
    _renderer.destroyOverlay(handle);
    _elements.erase(handle);
  }
}

void UIManager::clear() {
  for (auto &[handle, elem] : _elements) {
    _renderer.destroyOverlay(handle);
  }
  _elements.clear();
}

void UIManager::setVisible(UIElementHandle handle, bool visible) {
  if (_elements.contains(handle))
    _renderer.setOverlayVisible(handle, visible);
}

UIElement *UIManager::elementAt(UIElementHandle handle) {
  auto it = _elements.find(handle);
  return it == _elements.end() ? nullptr : &it->second;
}

void UIManager::process(float dt) {
  if (_elements.empty()) {
    return;
  }
  for (auto &[id, element] : _elements) {
    element.tick(dt);
    if (auto design = element.takeDesign()) {
      _renderer.setOverlay(id, design->get(), element.fgColor(),
                                  element.bgColor(), element.transparentSpaces());
      if (auto content = element.takeContent()) {
        _renderer.setOverlayRegion(id, element.writableArea(), content->get(),
                                   element.fgColor(), element.bgColor(), element.transparentSpaces());
      } else {
        _renderer.setOverlayRegion(id, element.writableArea(),
                                   element.peekContent(), element.fgColor(),
                                   element.bgColor(), element.transparentSpaces());
      }
    } else if (auto d = element.takeContent()) {
      _renderer.setOverlayRegion(id, element.writableArea(), d->get(),
                                 element.fgColor(), element.bgColor(), element.transparentSpaces());
    }
  }
}
