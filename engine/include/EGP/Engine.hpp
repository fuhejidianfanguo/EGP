#pragma once
#include <EGP/Config.hpp>
#include <EGP/DataStructs/KeyCode.hpp>
#include <EGP/Event.hpp>
#include <EGP/KeyCallbackRegistry.hpp>
#include <EGP/SFMLWindow.hpp>
#include <EGP/VulkanRenderer.hpp>
#include <EGP/utils/Overload.hpp>
#include <optional>

namespace EGP {
class Engine {
  using Callback = KeyCallbackRegistry::Callback;
  std::optional<window::SFMLWindow> m_window = std::nullopt;
  std::optional<VulkanRenderer> m_renderer = std::nullopt;
  KeyCallbackRegistry m_viewportCallbacks;
  KeyCallbackRegistry m_uiCallbacks;
  bool is_ui_mode = true;  // UI模式，若为true，理应令系统支持CJK
                           // IME及直接输入英文，反之触发Event。
  KeyMask m_prevMask{};

 public:
  Engine();
  void onViewportKeyPress(EGP::DataStructs::KeyCode key, Callback callback);
  void onViewportKeyPress(KeyMask keyMask, Callback callback);
  void onUIKeyPress(EGP::DataStructs::KeyCode key, Callback callback);
  void onUIKeyPress(KeyMask keyMask, Callback callback);
  void onViewportKeyHold(EGP::DataStructs::KeyCode key, Callback callback);
  void onViewportKeyHold(KeyMask keyMask, Callback callback);
  void onUIKeyHold(EGP::DataStructs::KeyCode key, Callback callback);
  void onUIKeyHold(KeyMask keyMask, Callback callback);
  void run();

 private:
  void updateMasks();
};
}  // namespace EGP
