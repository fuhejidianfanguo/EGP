#pragma once
#include <EGP/DataStructs/KeyCode.hpp>
#include <cstdint>
#include <variant>

namespace EGP {
struct WindowClosed {};
struct WindowResized {
  uint32_t width, height;
};

struct TextInput {
  char32_t codepoint;
};
struct FocusLost {};
using Event = std::variant<WindowClosed, WindowResized, TextInput, FocusLost>;
enum class EventResult {
  Ignored,  // 继续传给下一个处理层
  Handled   // 已处理，停止向下传递
};
}  // namespace EGP
