#include <EGP/KeyCallbackRegistry.hpp>
#include <utility>

namespace EGP {

void KeyCallbackRegistry::onKeyPress(DataStructs::KeyCode key,
                                     Callback callback) {
  m_keyPressCallbacks[key].push_back(std::move(callback));
}

void KeyCallbackRegistry::onKeyPress(KeyMask keyMask, Callback callback) {
  m_maskPressCallbacks[keyMask].push_back(std::move(callback));
}

void KeyCallbackRegistry::onKeyHold(DataStructs::KeyCode key,
                                    Callback callback) {
  m_keyHoldCallbacks[key].push_back(std::move(callback));
}

void KeyCallbackRegistry::onKeyHold(KeyMask keyMask, Callback callback) {
  m_maskHoldCallbacks[keyMask].push_back(std::move(callback));
}

void KeyCallbackRegistry::dispatchKeyPress(DataStructs::KeyCode key) const {
  auto it = m_keyPressCallbacks.find(key);
  if (it != m_keyPressCallbacks.end()) {
    for (const auto& callback : it->second) {
      if (callback() == EventResult::Handled) {
        return;
      }
    }
  }
}

void KeyCallbackRegistry::dispatchKeyHold(DataStructs::KeyCode key) const {
  auto it = m_keyHoldCallbacks.find(key);
  if (it != m_keyHoldCallbacks.end()) {
    for (const auto& callback : it->second) {
      if (callback() == EventResult::Handled) {
        break;
      }
    }
  }
}

void KeyCallbackRegistry::dispatchMaskPress(const KeyMask& cur,
                                            const KeyMask& prev) const {
  for (const auto& [mask, callbacks] : m_maskPressCallbacks) {
    const bool now = (cur & mask) == mask;
    const bool before = (prev & mask) == mask;
    if (now && !before) {
      for (const auto& callback : callbacks) {
        if (callback() == EventResult::Handled) {
          break;
        }
      }
    }
  }
}

void KeyCallbackRegistry::dispatchMaskHold(const KeyMask& cur) const {
  for (const auto& [mask, callbacks] : m_maskHoldCallbacks) {
    if ((cur & mask) == mask) {
      for (const auto& callback : callbacks) {
        if (callback() == EventResult::Handled) {
          break;
        }
      }
    }
  }
}

void KeyCallbackRegistry::update(const KeyMask& cur,
                                const KeyMask& prev) const {
  const KeyMask changed = cur ^ prev;
  const KeyMask pressedEdge = cur & changed;

  for (std::size_t i = 0; i < pressedEdge.size(); ++i) {
    if (pressedEdge.test(i)) {
      dispatchKeyPress(static_cast<DataStructs::KeyCode>(i));
    }
  }

  for (std::size_t i = 0; i < cur.size(); ++i) {
    if (cur.test(i)) {
      dispatchKeyHold(static_cast<DataStructs::KeyCode>(i));
    }
  }

  if (changed.any()) {
    dispatchMaskPress(cur, prev);
  }
  dispatchMaskHold(cur);
}
}  // namespace EGP
