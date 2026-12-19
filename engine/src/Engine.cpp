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

void Engine::dispatchKey(DataStructs::KeyCode key) {
  if (is_ui_mode) {
    auto it = m_uiCallbacks.find(key);
    if (it != m_uiCallbacks.end()) {
      for (const auto& callback : it->second) {
        if (callback() == EventResult::Handled) {
          return;
        }
      }
    }
  } else {
    auto it = m_viewportCallbacks.find(key);
    if (it != m_viewportCallbacks.end()) {
      for (const auto& callback : it->second) {
        if (callback() == EventResult::Handled) {
          return;
        }
      }
    }
  }
}

void Engine::updateMasks() {
  const KeyMask cur = m_window->getKeyboardState().bits();
  const KeyMask changed = cur ^ m_prevMask;

  const KeyMask pressedEdge = cur & changed;
  for (std::size_t i = 0; i < pressedEdge.size(); ++i) {
    if (pressedEdge.test(i)) {
      dispatchKey(static_cast<DataStructs::KeyCode>(i));
    }
  }

  const auto dispatchHoldKey = [](const auto& table,
                                  DataStructs::KeyCode key) {
    auto it = table.find(key);
    if (it != table.end()) {
      for (const auto& callback : it->second) {
        if (callback() == EventResult::Handled) {
          break;
        }
      }
    }
  };
  for (std::size_t i = 0; i < cur.size(); ++i) {
    if (cur.test(i)) {
      const auto key = static_cast<DataStructs::KeyCode>(i);
      if (is_ui_mode) {
        dispatchHoldKey(m_uiHoldCallbacks, key);
      } else {
        dispatchHoldKey(m_viewportHoldCallbacks, key);
      }
    }
  }

  const auto dispatchMaskEdges = [this, &cur](const auto& masks) {
    for (const auto& [mask, callbacks] : masks) {
      const bool now = (cur & mask) == mask;
      const bool before = (m_prevMask & mask) == mask;
      if (now && !before) {
        for (const auto& callback : callbacks) {
          if (callback() == EventResult::Handled) {
            break;
          }
        }
      }
    }
  };
  if (changed.any()) {
    if (is_ui_mode) {
      dispatchMaskEdges(m_uiMasks);
    } else {
      dispatchMaskEdges(m_viewportMasks);
    }
  }

  const auto dispatchMaskHolds = [&cur](const auto& masks) {
    for (const auto& [mask, callbacks] : masks) {
      if ((cur & mask) == mask) {
        for (const auto& callback : callbacks) {
          if (callback() == EventResult::Handled) {
            break;
          }
        }
      }
    }
  };
  if (is_ui_mode) {
    dispatchMaskHolds(m_uiHoldMasks);
  } else {
    dispatchMaskHolds(m_viewportHoldMasks);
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
  m_uiCallbacks[key].push_back(std::move(callback));
}

void Engine::onUIKeyPress(KeyMask keyMask, Callback callback) {
  m_uiMasks[keyMask].push_back(std::move(callback));
}

void Engine::onViewportKeyPress(KeyMask keyMask, Callback callback) {
  m_viewportMasks[keyMask].push_back(std::move(callback));
}

void Engine::onViewportKeyPress(EGP::DataStructs::KeyCode key,
                                Callback callback) {
  m_viewportCallbacks[key].push_back(std::move(callback));
}

void Engine::onUIKeyHold(EGP::DataStructs::KeyCode key, Callback callback) {
  m_uiHoldCallbacks[key].push_back(std::move(callback));
}

void Engine::onUIKeyHold(KeyMask keyMask, Callback callback) {
  m_uiHoldMasks[keyMask].push_back(std::move(callback));
}

void Engine::onViewportKeyHold(EGP::DataStructs::KeyCode key,
                               Callback callback) {
  m_viewportHoldCallbacks[key].push_back(std::move(callback));
}

void Engine::onViewportKeyHold(KeyMask keyMask, Callback callback) {
  m_viewportHoldMasks[keyMask].push_back(std::move(callback));
}
}  // namespace EGP
