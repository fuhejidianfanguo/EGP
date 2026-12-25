#pragma once
#include <optional>
#include <string>
#include <utility>
#include <EGP/DataStructs/KeyCode.hpp>
#include <EGP/Event.hpp>
#include <EGP/KeyboardState.hpp>
#include <EGP/Window.hpp>
#include <SFML/Window/Event.hpp>
#include <SFML/Window/Keyboard.hpp>
#include <SFML/Window/VideoMode.hpp>
#include <SFML/Window/Vulkan.hpp>
#include <SFML/Window/WindowBase.hpp>

namespace EGP::window {
class SFMLWindow : public impl::window::WindowBase<SFMLWindow> {
  friend class WindowBase<SFMLWindow>;
  std::optional<sf::WindowBase> m_window = std::nullopt;
  std::string m_applicationName = "Application";

  // implementation of the CRTP collection

  /// @brief 创建SFML窗口
  void createImpl();

  /// @brief 检查窗口是否打开
  /// @return 如果窗口打开则返回 true，否则返回 false。
  bool isOpenImpl() const;

  /// @brief 轮询并转换为 EGP 事件
  /// @return 如果存在事件返回对应的 EGP::Event，否则返回 std::nullopt
  std::optional<EGP::Event> pollEventImpl();

  /// @brief 获取原生窗口句柄
  /// @return 原生窗口句柄
  auto getNativeWindowHandleImpl() const;

 public:
  EGP::KeyboardState m_keyboardState;

  /// @brief 关闭窗口
  auto close() { m_window->close(); }

  /// @brief 创建 Vulkan 表面
  /// @param instance Vulkan 实例
  /// @return 创建的 Vulkan 表面
  auto createSurface(VkInstance instance) -> VkSurfaceKHR;

  /// @brief 获取帧缓冲区的大小
  /// @return 一个包含帧缓冲区宽度和高度的 `std::pair<uint32_t, uint32_t>` 对象
  auto getFramebufferSize() -> std::pair<uint32_t, uint32_t>;

  const EGP::KeyboardState& getKeyboardState() const { return m_keyboardState; }

  auto clearKeyboardState() { m_keyboardState.clear(); }

  ~SFMLWindow() = default;

  // setters

  /// @brief 设置应用程序名称
  /// @param applicationName 要设置的应用程序名称
  /// @return SFMLWindow对象的左值引用
  SFMLWindow& setApplicationName(std::string applicationName);

  void switchKeyboardState();

  /// @brief 将 SFML 事件映射到 EGP 事件
  /// @param event SFML 事件
  /// @return 对应的 EGP 事件，若不关心该事件则返回 std::nullopt
  static std::optional<EGP::Event> mapSFMLEventToEGPEvent(
      const sf::Event& event);
};

}  // namespace EGP::window
