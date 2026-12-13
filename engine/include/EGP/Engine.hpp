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
class Engine {
  using Callback = std::function<EventResult()>;
  std::optional<window::SFMLWindow> m_window = std::nullopt;
  std::optional<VulkanRenderer> m_renderer = std::nullopt;
  std::unordered_map<EGP::DataStructs::KeyCode, std::vector<Callback>>
      m_viewportCallbacks;
  std::unordered_map<EGP::DataStructs::KeyCode, std::vector<Callback>>
      m_uiCallbacks;
  bool is_ui_mode = true;  // UI模式，若为true，理应令系统支持CJK
                           // IME及直接输入英文，反之触发Event。

 public:
  Engine();
  void onViewportKeyPress(EGP::DataStructs::KeyCode key, Callback callback) {
    m_viewportCallbacks[key].push_back(std::move(callback));
  }
  void onUIKeyPress(EGP::DataStructs::KeyCode key, Callback callback) {
    m_uiCallbacks[key].push_back(std::move(callback));
  }
  void run();

 private:
  void dispatchKey();
};
}  // namespace EGP
