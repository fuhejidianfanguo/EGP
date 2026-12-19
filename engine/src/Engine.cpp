#include <EGP/Engine.hpp>
#include <type_traits>

namespace {}  // namespace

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

void Engine::updateMasks() {
  const KeyMask cur = m_window->getKeyboardState().bits();
  if (is_ui_mode) {
    m_uiCallbacks.update(cur, m_prevMask);
  } else {
    m_viewportCallbacks.update(cur, m_prevMask);
  }

  m_prevMask = cur;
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
    updateMasks();
  }
}

void Engine::onUIKeyPress(EGP::DataStructs::KeyCode key, Callback callback) {
  m_uiCallbacks.onKeyPress(key, std::move(callback));
}

void Engine::onUIKeyPress(KeyMask keyMask, Callback callback) {
  m_uiCallbacks.onKeyPress(keyMask, std::move(callback));
}

void Engine::onViewportKeyPress(KeyMask keyMask, Callback callback) {
  m_viewportCallbacks.onKeyPress(keyMask, std::move(callback));
}

void Engine::onViewportKeyPress(EGP::DataStructs::KeyCode key,
                                Callback callback) {
  m_viewportCallbacks.onKeyPress(key, std::move(callback));
}

void Engine::onUIKeyHold(EGP::DataStructs::KeyCode key, Callback callback) {
  m_uiCallbacks.onKeyHold(key, std::move(callback));
}

void Engine::onUIKeyHold(KeyMask keyMask, Callback callback) {
  m_uiCallbacks.onKeyHold(keyMask, std::move(callback));
}

void Engine::onViewportKeyHold(EGP::DataStructs::KeyCode key,
                               Callback callback) {
  m_viewportCallbacks.onKeyHold(key, std::move(callback));
}

void Engine::onViewportKeyHold(KeyMask keyMask, Callback callback) {
  m_viewportCallbacks.onKeyHold(keyMask, std::move(callback));
}
}  // namespace EGP
