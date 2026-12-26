#pragma once

#include <EGP/DataStructs/KeyCode.hpp>
#include <bitset>
#include <concepts>
#include <cstddef>
#include <stdexcept>

namespace EGP {

using KeyMask =
    std::bitset<static_cast<std::size_t>(EGP::DataStructs::KeyCount)>;

struct MaskHash {
  static constexpr std::size_t kHashMultiplier = 31;
  std::size_t operator()(const KeyMask& m) const noexcept {
    std::size_t h = 0;
    for (std::size_t i = 0; i < m.size(); ++i) {
      h = h * kHashMultiplier + static_cast<std::size_t>(m.test(i));
    }
    return h;
  }
};

template <std::same_as<DataStructs::KeyCode>... Keys>
  requires(sizeof...(Keys) >= 2)
constexpr bool hasDuplicateKeys(Keys... keys) {
  KeyMask seen;
  bool dup = false;
  auto check = [&](DataStructs::KeyCode k) {
    const auto index = static_cast<std::size_t>(k);
    if (index >= seen.size()) {
      return;
    }
    if (seen.test(index)) {
      dup = true;
    } else {
      seen.set(index, true);
    }
  };
  (check(keys), ...);
  return dup;
}

template <std::same_as<DataStructs::KeyCode>... Keys>
  requires(sizeof...(Keys) >= 2)
KeyMask makeMaskRuntime(Keys... keys) {
  if (hasDuplicateKeys(keys...)) {
    throw std::invalid_argument("makeMaskRuntime: duplicate keys");
  }
  KeyMask mask;
  for (const auto k : {keys...}) {
    const auto index = static_cast<std::size_t>(k);
    if (index < mask.size()) {
      mask.set(index, true);
    }
  }
  return mask;
}

template <std::same_as<DataStructs::KeyCode>... Keys>
  requires(sizeof...(Keys) >= 2)
consteval KeyMask makeMask(Keys... keys) {
  if (hasDuplicateKeys(keys...)) {
    // 编译期走到这里就直接编译失败
    throw "makeMask: duplicate keys";
  }
  KeyMask mask;
  for (const auto k : {keys...}) {
    const auto index = static_cast<std::size_t>(k);
    if (index < mask.size()) {
      mask.set(index, true);
    }
  }
  return mask;
}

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
  KeyMask m_pressed;
};
}  // namespace EGP