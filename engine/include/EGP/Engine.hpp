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
struct EngineConfig {
  std::string applicationName = "EGP Application";
  uint32_t windowWidth{800};
  uint32_t windowHeight{600};

  EngineConfig& setApplicationName(std::string name);
  EngineConfig& setWindowWidth(uint32_t width);
  EngineConfig& setWindowHeight(uint32_t height);
};
class Engine {
  using Callback = KeyCallbackRegistry::Callback;
  std::optional<window::SFMLWindow> m_window = std::nullopt;
  std::optional<VulkanRenderer> m_renderer = std::nullopt;
  KeyCallbackRegistry m_viewportCallbacks;
  KeyCallbackRegistry m_uiCallbacks;
  bool is_ui_mode = true;
  KeyMask m_prevMask{};
  EngineConfig m_config;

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
  int run();

  EngineConfig& getConfig() { return m_config; }

 private:
  void updateMasks();
};
}  // namespace EGP
