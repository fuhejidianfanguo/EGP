#include <EGP/Engine.hpp>
#include <cstdlib>
#include <exception>
#include <iostream>
#include <type_traits>

namespace {}  // namespace

namespace EGP {

Engine::Engine() {
  VulkanRenderer::makeInstance(
      []() -> const std::vector<const char*> {
        return sf::Vulkan::getGraphicsRequiredInstanceExtensions();
      },
      []() -> const std::vector<const char*> {
        return {vk::KHRSwapchainExtensionName};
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

int Engine::run() try {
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
  return EXIT_SUCCESS;
} catch (std::exception& error) {
  std::cerr << "Exception: " << error.what() << std::endl;
  return EXIT_FAILURE;
} catch (...) {
  std::cerr << "Unknown Exception." << std::endl;
  return EXIT_FAILURE;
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

EngineConfig& EngineConfig::setWindowHeight(uint32_t height) {
  windowHeight = height;
  return *this;
}

EngineConfig& EngineConfig::setWindowWidth(uint32_t width) {
  windowWidth = width;
  return *this;
}

EngineConfig& EngineConfig::setApplicationName(std::string name) {
  applicationName = std::move(name);
  return *this;
}
}  // namespace EGP
