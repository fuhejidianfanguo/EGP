#pragma once
#include <concepts>

namespace EGP::impl::window {
///
///
template <typename T>
concept WindowImpl = requires(T window) {
  { window.createImpl() } -> std::same_as<void>;
  { window.isOpenImpl() } -> std::same_as<bool>;
  window.getNativeWindowHandleImpl();
  window.pollEventImpl();
};

class IWindow {
 public:
  IWindow() = default;
  IWindow(const IWindow&) = delete;
  IWindow& operator=(const IWindow&) = delete;
  IWindow(IWindow&&) = delete;
  IWindow& operator=(IWindow&&) = delete;

  virtual ~IWindow() = default;

  virtual void create() = 0;
  virtual bool isOpen() const = 0;
};

template <typename T>
class WindowBase : public IWindow {
 public:
  void create() override { static_cast<T*>(this)->createImpl(); }
  bool isOpen() const override {
    return static_cast<const T*>(this)->isOpenImpl();
  }
  auto pollEvent() { return static_cast<T*>(this)->pollEventImpl(); }
  auto getNativeWindowHandle() const {
    return static_cast<const T*>(this)->getNativeWindowHandleImpl();
  }

 private:
  static void checkImpl() {
    static_assert(WindowImpl<T>, "the type T must implement WindowImpl");
  }
};

}  // namespace EGP::impl::window
