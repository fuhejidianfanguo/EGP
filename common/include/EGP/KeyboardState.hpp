#pragma once

#include <EGP/DataStructs/KeyCode.hpp>
#include <bitset>
#include <cstddef>

namespace EGP {
class KeyboardState {
 public:
  void set(EGP::DataStructs::KeyCode key, bool pressed) {
    const auto index = static_cast<int>(key);
    if (index < 0 || index >= static_cast<int>(EGP::DataStructs::KeyCount)) {
      return;
    }
    m_pressed.set(static_cast<std::size_t>(index), pressed);
  }

  bool isPressed(EGP::DataStructs::KeyCode key) const {
    const auto index = static_cast<int>(key);
    if (index < 0 || index >= static_cast<int>(EGP::DataStructs::KeyCount)) {
      return false;
    }
    return m_pressed.test(static_cast<std::size_t>(index));
  }

  std::size_t pressedCount() const { return m_pressed.count(); }

  const auto& bits() const { return m_pressed; }

  void clear() { m_pressed.reset(); }

 private:
  std::bitset<static_cast<std::size_t>(EGP::DataStructs::KeyCount)> m_pressed;
};
}  // namespace EGP