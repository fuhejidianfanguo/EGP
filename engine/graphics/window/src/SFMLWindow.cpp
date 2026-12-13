#include <EGP/SFMLWindow.hpp>

#include "EGP/DataStructs/KeyCode.hpp"

namespace EGP::window {

void SFMLWindow::createImpl() {
  m_window = sf::WindowBase(sf::VideoMode({800, 600}), m_applicationName,
                            sf::Style::Default);
}

bool SFMLWindow::isOpenImpl() const {
  return m_window.has_value() ? m_window->isOpen() : false;
}

std::optional<EGP::Event> SFMLWindow::pollEventImpl() {
  const std::optional<sf::Event> event = m_window->pollEvent();
  return event.has_value() ? mapSFMLEventToEGPEvent(*event) : std::nullopt;
}

std::optional<EGP::Event> SFMLWindow::mapSFMLEventToEGPEvent(
    const sf::Event& event) {
  if (event.is<sf::Event::Closed>()) {
    return EGP::WindowClosed{};
  }
  if (const auto* resized = event.getIf<sf::Event::Resized>()) {
    return EGP::WindowResized{resized->size.x, resized->size.y};
  }
  if (const auto* textEntered = event.getIf<sf::Event::TextEntered>()) {
    return EGP::TextInput{static_cast<char32_t>(textEntered->unicode)};
  }
  return std::nullopt;
}

auto SFMLWindow::getNativeWindowHandleImpl() const {
  return m_window.has_value() ? m_window->getNativeHandle()
                              : sf::WindowHandle{};
}

auto SFMLWindow::getFramebufferSize() -> std::pair<uint32_t, uint32_t> {
  if (!m_window.has_value()) {
    throw std::runtime_error("SFMLWindow: window is not created");
  }
  return std::make_pair(m_window->getSize().x, m_window->getSize().y);
}

VkSurfaceKHR SFMLWindow::createSurface(VkInstance instance) {
  if (!m_window.has_value()) {
    throw std::runtime_error("SFMLWindow: window is not created");
  }
  VkSurfaceKHR surface = nullptr;
  if (!m_window->createVulkanSurface(instance, surface)) {
    throw std::runtime_error("SFMLWindow: failed to create Vulkan surface");
  }
  return surface;
}

SFMLWindow& SFMLWindow::setApplicationName(std::string applicationName) {
  m_applicationName = std::move(applicationName);
  return *this;
}

void SFMLWindow::switchKeyboardState() {
  if (!m_window.has_value()) {
    throw std::runtime_error("SFMLWindow: window is not created");
  }
  if (m_window->hasFocus()) {
    for (auto i{0}; i < sf::Keyboard::KeyCount; ++i) {
      if (sf::Keyboard::isKeyPressed(static_cast<sf::Keyboard::Key>(i))) {
        m_keyboardState.set(static_cast<EGP::DataStructs::KeyCode>(i), true);
      } else {
        m_keyboardState.set(static_cast<EGP::DataStructs::KeyCode>(i), false);
      }
    }
  } else {
    m_keyboardState.clear();
  }
}

}  // namespace EGP::window
