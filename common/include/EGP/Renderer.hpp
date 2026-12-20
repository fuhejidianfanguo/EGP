#pragma once

#include <EGP/Frame.hpp>

namespace EGP::impl::renderer {

/// 使用 CRTP 模式实现的渲染器基类。
class Renderer {
 public:
  void initContext(this auto& self) { self.initContextImpl(); }
  auto setSurface(this auto& self, auto surface) {
    return self.setSurfaceImpl(surface);
  }

  auto beginFrame(this auto& self) { return self.beginFrameImpl(); }

  void createTexture(this auto& self) { self.createTextureImpl(); }
  void destroyTexture(this auto& self) { self.destroyTextureImpl(); }
};
}  // namespace EGP::impl::renderer
