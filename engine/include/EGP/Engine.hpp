#pragma once
#include <EGP/Config.hpp>
#include <EGP/DataStructs/KeyCode.hpp>
#include <EGP/Event.hpp>
#include <EGP/SFMLWindow.hpp>
#include <EGP/VulkanRenderer.hpp>
#include <EGP/utils/Overload.hpp>
#include <functional>
#include <optional>
#include <unordered_map>
#include <vector>

namespace EGP {
enum class EventResult { Ignored, Handled };

class Engine {
  using Callback = std::function<EventResult()>;
  std::optional<window::SFMLWindow> m_window = std::nullopt;
  std::optional<VulkanRenderer> m_renderer = std::nullopt;
  std::unordered_map<EGP::DataStructs::KeyCode, std::vector<Callback>>
      m_viewportCallbacks;
  std::unordered_map<EGP::DataStructs::KeyCode, std::vector<Callback>>
      m_uiCallbacks;
  std::unordered_map<EGP::DataStructs::KeyCode, std::vector<Callback>>
      m_viewportHoldCallbacks;
  std::unordered_map<EGP::DataStructs::KeyCode, std::vector<Callback>>
      m_uiHoldCallbacks;
  std::unordered_map<KeyMask, std::vector<Callback>, MaskHash> m_uiMasks;
  std::unordered_map<KeyMask, std::vector<Callback>, MaskHash> m_viewportMasks;
  std::unordered_map<KeyMask, std::vector<Callback>, MaskHash> m_uiHoldMasks;
  std::unordered_map<KeyMask, std::vector<Callback>, MaskHash>
      m_viewportHoldMasks;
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
  void dispatchKey(EGP::DataStructs::KeyCode);
  void updateMasks();
};
}  // namespace EGP
