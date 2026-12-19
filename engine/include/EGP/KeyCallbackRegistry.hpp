#pragma once

#include <EGP/DataStructs/KeyCode.hpp>
#include <EGP/KeyboardState.hpp>
#include <functional>
#include <unordered_map>
#include <vector>

namespace EGP {
enum class EventResult {
  Ignored,
  Handled
};

class KeyCallbackRegistry {
 public:
  using Callback = std::function<EventResult()>;

  void onKeyPress(DataStructs::KeyCode key, Callback callback);
  void onKeyPress(KeyMask keyMask, Callback callback);
  void onKeyHold(DataStructs::KeyCode key, Callback callback);
  void onKeyHold(KeyMask keyMask, Callback callback);
  void update(const KeyMask& cur, const KeyMask& prev) const;

 private:
  using KeyCallbackTable =
      std::unordered_map<DataStructs::KeyCode, std::vector<Callback>>;
  using MaskCallbackTable =
      std::unordered_map<KeyMask, std::vector<Callback>, MaskHash>;

  KeyCallbackTable m_keyPressCallbacks;
  KeyCallbackTable m_keyHoldCallbacks;
  MaskCallbackTable m_maskPressCallbacks;
  MaskCallbackTable m_maskHoldCallbacks;

  void dispatchKeyPress(DataStructs::KeyCode key) const;
  void dispatchKeyHold(DataStructs::KeyCode key) const;
  void dispatchMaskPress(const KeyMask& cur, const KeyMask& prev) const;
  void dispatchMaskHold(const KeyMask& cur) const;
};
}  // namespace EGP
