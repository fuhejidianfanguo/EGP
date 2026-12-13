#include <EGP/Engine.hpp>
#include <type_traits>

namespace EGP {

Engine::Engine() {
  VulkanRenderer::makeInstance([]() -> const std::vector<const char*> {
    auto extensions = sf::Vulkan::getGraphicsRequiredInstanceExtensions();
    if (EGP::config::is_debug) {
      extensions.push_back(vk::EXTDebugUtilsExtensionName);
    }
    return extensions;
  });
  m_window.emplace();
  m_window->create();
  m_renderer.emplace(
      [this]() -> std::pair<std::uint32_t, std::uint32_t> {
        return m_window->getFramebufferSize();
      },
      [this]() -> vk::SurfaceKHR {
        return m_window->createSurface(
            static_cast<VkInstance>(m_renderer->getVkInstance()));
      });
  m_renderer->initContext();
}

void Engine::dispatchKey() {
  auto uiIt = m_uiCallbacks.find(key);
  if (uiIt != m_uiCallbacks.end()) {
    for (const auto& callback : uiIt->second) {
      if (callback() == EventResult::Handled) {
        return;
      }
    }
  }

  auto viewportIt = m_viewportCallbacks.find(key);
  if (viewportIt != m_viewportCallbacks.end()) {
    for (const auto& callback : viewportIt->second) {
      if (callback() == EventResult::Handled) {
        return;
      }
    }
  }
}

void Engine::run() {
  while (m_window.has_value() && m_window->isOpen()) {
    while (const std::optional<EGP::Event> event = m_window->pollEvent()) {
      std::visit(
          EGP::utils::overload{
              [this](const EGP::WindowClosed&) { m_window->close(); },
              [this](const EGP::WindowResized&) { /* TODO */ },
              [this](const EGP::TextInput&) {
                if (is_ui_mode) { /* TODO */
                }
              },
              [this](const EGP::FocusLost&) { m_window->clearKeyboardState(); },

          },
          *event);
    }
    m_window->switchKeyboardState();
    d
  }
}

}  // namespace EGP
