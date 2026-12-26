#pragma once
#include <assert.h>

#include <EGP/Config.hpp>
#include <EGP/Renderer.hpp>
#include <algorithm>
#include <atomic>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <functional>
#include <iostream>
#include <limits>
#include <memory>
#include <mutex>
#include <optional>
#include <stdexcept>
#include <utility>
#include <vector>
#include <vulkan/vulkan.hpp>
#include <vulkan/vulkan_raii.hpp>

namespace EGP {

class VulkanRenderer;

class VulkanFrame : public impl::renderer::FrameBase<VulkanFrame> {
  friend class VulkanRenderer;

 public:
  using ClearColor = vk::ClearColorValue;
  using ClipRect = vk::Rect2D;

  VulkanFrame(VulkanRenderer& renderer, vk::CommandBuffer commandBuffer,
              std::uint32_t frameIndex, std::uint32_t imageIndex,
              vk::Extent2D extent);
  VulkanFrame(const VulkanFrame&) = delete;
  VulkanFrame& operator=(const VulkanFrame&) = delete;
  VulkanFrame(VulkanFrame&& other) noexcept;
  VulkanFrame& operator=(VulkanFrame&& other) noexcept;
  ~VulkanFrame() noexcept;

  void clearImpl(ClearColor color);
  void pushClipImpl(ClipRect clip);
  void popClipImpl();
  template <typename DrawCommand>
  void drawImpl(DrawCommand&& drawCommand) {
    if (m_rootClip.extent.width != 0 && m_rootClip.extent.height != 0 &&
        (m_clipStack.empty() || !m_clipStack.back().empty)) {
      std::invoke(std::forward<DrawCommand>(drawCommand), m_commandBuffer);
    }
  }
  void submitImpl() noexcept;

 private:
  struct ClipRegion {
    ClipRect rect;
    bool empty;
  };

  VulkanRenderer* m_renderer;
  vk::CommandBuffer m_commandBuffer;
  std::uint32_t m_frameIndex;
  std::uint32_t m_imageIndex;
  ClipRect m_rootClip;
  std::vector<ClipRegion> m_clipStack;
  bool m_submitted = false;
};

static_assert(impl::renderer::FrameImpl<VulkanFrame>);

class VulkanRenderer : public impl::renderer::Renderer {
  friend class Renderer;
  friend class VulkanFrame;

 private:
  static constexpr std::uint32_t kMaxFramesInFlight = 2;
  inline static vk::raii::Context context;
  inline static vk::raii::Instance instance = nullptr;
  inline static vk::raii::DebugUtilsMessengerEXT debugMessenger = nullptr;
  vk::raii::SurfaceKHR m_surface = nullptr;
  vk::raii::PhysicalDevice m_physicalDevice = nullptr;
  vk::raii::Device m_device = nullptr;
  vk::raii::Queue m_queue = nullptr;
  vk::raii::SwapchainKHR m_swapChain = nullptr;
  std::vector<vk::Image> m_swapChainImages;
  vk::SurfaceFormatKHR m_swapChainSurfaceFormat;
  vk::Extent2D m_swapChainExtent;
  std::vector<vk::raii::ImageView> m_swapChainImageViews;
  vk::raii::CommandPool m_commandPool = nullptr;
  std::vector<vk::raii::CommandBuffer> m_commandBuffers;
  std::vector<vk::raii::Semaphore> m_imageAvailableSemaphores;
  std::vector<vk::raii::Semaphore> m_renderFinishedSemaphores;
  std::vector<vk::raii::Fence> m_inFlightFences;
  std::vector<bool> m_swapChainImageInitialized;
  std::uint32_t m_queueFamilyIndex = 0;
  std::uint32_t m_currentFrameIndex = 0;
  bool m_frameActive = false;
  bool m_swapChainNeedsRecreation = false;
  bool m_asyncFrameErrorRecoverable = false;
  std::optional<vk::Result> m_asyncFrameError;

  inline static std::once_flag instanceInitFlag;
  inline static std::atomic<bool> instanceInitialized{false};

  inline static std::function<std::vector<const char*>()>
      getRequiredInstanceExtensionsFunction;
  inline static std::function<std::vector<const char*>()>
      getRequiredDeviceExtensionsFunction;

  VulkanRenderer& initContextImpl();
  VulkanRenderer& setSurfaceImpl(vk::SurfaceKHR surface);
  /// A frame must not outlive this renderer. While a frame is alive, do not
  /// allocate or reset command buffers from its command pool; transient work
  /// such as uploads must use a separate command pool.
  VulkanFrame beginFrameImpl();
  void submitFrameImpl(VulkanFrame& frame) noexcept;
  void createCommandResources();
  void recreateSwapChain();

  std::function<std::pair<std::uint32_t, std::uint32_t>()>
      getFramebufferSizeFunction;
  std::function<vk::SurfaceKHR()> getSurfaceFunction;

 private:
  /// @cond INTERNAL
  static void createInstance();
  static void setupDebugMessenger();
  void createSurface();
  void pickPhysicalDevice();
  void createLogicalDevice();
  void createSwapChain();
  void createImageViews();
  bool isDeviceSuitable(vk::raii::PhysicalDevice const& physicalDevice);
  vk::Extent2D chooseSwapExtent(vk::SurfaceCapabilitiesKHR const& capabilities);
  static vk::SurfaceFormatKHR chooseSwapSurfaceFormat(
      const std::vector<vk::SurfaceFormatKHR>& availableFormats);
  static vk::PresentModeKHR chooseSwapPresentMode(
      std::vector<vk::PresentModeKHR> const& availablePresentModes);
  static uint32_t chooseSwapMinImageCount(
      vk::SurfaceCapabilitiesKHR const& surfaceCapabilities);
  /// @endcond

 public:
  /// @brief VulkanRenderer constructor
  /// @param getFramebufferSize function to get framebuffer size
  /// @param getSurface function to get Vulkan surface
  ///
  VulkanRenderer(std::function<std::pair<std::uint32_t, std::uint32_t>()>
                     getFramebufferSize,
                 std::function<vk::SurfaceKHR()> getSurface);

  /// @brief Make VulkanRenderer instance
  /// @param getRequiredInstanceExtensions Window-system required instance
  /// extensions
  /// @param getRequiredDeviceExtensions Device-required extensions. Defaults
  /// to the swapchain extension, which a Vulkan renderer always requires.
  ///
  static void makeInstance(
      std::function<std::vector<const char*>()>
          getRequiredInstanceExtensions,
      std::function<std::vector<const char*>()>
          getRequiredDeviceExtensions = [] {
        return std::vector<const char*>{vk::KHRSwapchainExtensionName};
      });
  VulkanRenderer(const VulkanRenderer&) = delete;
  VulkanRenderer& operator=(const VulkanRenderer&) = delete;
  VulkanRenderer(VulkanRenderer&&) noexcept = delete;
  VulkanRenderer& operator=(const VulkanRenderer&&) noexcept = delete;
  ~VulkanRenderer() noexcept;

  VulkanRenderer& setFramebufferSizeGetter(
      std::function<std::pair<std::uint32_t, std::uint32_t>()> getter) {
    getFramebufferSizeFunction = std::move(getter);
    return *this;
  }

  VulkanRenderer& setFramebufferSizeFunction(
      std::function<std::pair<std::uint32_t, std::uint32_t>()> function) {
    getFramebufferSizeFunction = std::move(function);
    return *this;
  }

  VulkanRenderer& setSurfaceFunction(std::function<vk::SurfaceKHR()> function) {
    getSurfaceFunction = std::move(function);
    return *this;
  }

  static VkInstance getVkInstance() {
    return static_cast<VkInstance>(*instance);
  }
};
}  // namespace EGP
