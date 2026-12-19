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
}  // namespace EGP
