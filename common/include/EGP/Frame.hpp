#pragma once

#include <concepts>
#include <utility>

namespace EGP::impl::renderer {

template <typename T>
concept FrameImpl = requires(T& frame, typename T::ClearColor color,
                             typename T::ClipRect clip) {
  { frame.clearImpl(color) } -> std::same_as<void>;
  { frame.pushClipImpl(clip) } -> std::same_as<void>;
  { frame.popClipImpl() } -> std::same_as<void>;
  { frame.submitImpl() } -> std::same_as<void>;
};

template <typename T>
class FrameBase {
 public:
  void clear(this auto& self, auto&&... args) {
    self.clearImpl(std::forward<decltype(args)>(args)...);
  }

  void pushClip(this auto& self, auto&&... args) {
    self.pushClipImpl(std::forward<decltype(args)>(args)...);
  }

  void popClip(this auto& self) { self.popClipImpl(); }

  decltype(auto) draw(this auto& self, auto&&... args) {
    return self.drawImpl(std::forward<decltype(args)>(args)...);
  }
};

}  // namespace EGP::impl::renderer
