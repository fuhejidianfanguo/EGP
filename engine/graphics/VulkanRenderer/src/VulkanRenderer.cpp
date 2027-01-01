#include <EGP/VulkanRenderer.hpp>

namespace {

using namespace EGP::config;

const std::vector<char const*> validationLayers = {
    "VK_LAYER_KHRONOS_validation"};

static VKAPI_ATTR vk::Bool32 VKAPI_CALL debugCallback(
    vk::DebugUtilsMessageSeverityFlagBitsEXT severity,
    vk::DebugUtilsMessageTypeFlagsEXT type,
    const vk::DebugUtilsMessengerCallbackDataEXT* pCallbackData, void*) {
  if (severity == vk::DebugUtilsMessageSeverityFlagBitsEXT::eError ||
      severity == vk::DebugUtilsMessageSeverityFlagBitsEXT::eWarning) {
    std::cerr << "validation layer: type " << vk::to_string(type)
              << " msg: " << pCallbackData->pMessage << std::endl;
  }
  return vk::False;
}

}  // namespace

void EGP::VulkanRenderer::createInstance() {
  vk::ApplicationInfo appInfo{};
  appInfo.setPApplicationName("EGP")
      .setApplicationVersion(VK_MAKE_API_VERSION(0, 0, 0, 1))
      .setPEngineName("EGP")
      .setEngineVersion(VK_MAKE_API_VERSION(0, 0, 0, 1))
      .setApiVersion(vk::ApiVersion13);

  // Get the required layers
  std::vector<char const*> requiredLayers;
  if constexpr (enable_vulkan_validation) {
    requiredLayers.assign(validationLayers.begin(), validationLayers.end());

    // Check if the required layers are supported by the Vulkan implementation.
    auto layerProperties = context.enumerateInstanceLayerProperties();
    auto unsupportedLayerIt = std::ranges::find_if(
        requiredLayers, [&layerProperties](auto const& requiredLayer) {
          return std::ranges::none_of(
              layerProperties, [requiredLayer](auto const& layerProperty) {
                return strcmp(layerProperty.layerName, requiredLayer) == 0;
              });
        });
    if (unsupportedLayerIt != requiredLayers.end()) {
      throw std::runtime_error("Required layer not supported: " +
                               std::string(*unsupportedLayerIt));
    }
  }

  auto requiredInstanceExtensions = getRequiredInstanceExtensionsFunction();
  if (std::ranges::none_of(requiredInstanceExtensions, [](auto extension) {
        return strcmp(extension, vk::KHRSurfaceExtensionName) == 0;
      })) {
    requiredInstanceExtensions.push_back(vk::KHRSurfaceExtensionName);
  }
  if constexpr (enable_vulkan_validation) {
    if (std::ranges::none_of(requiredInstanceExtensions, [](auto extension) {
          return strcmp(extension, vk::EXTDebugUtilsExtensionName) == 0;
        })) {
      requiredInstanceExtensions.push_back(vk::EXTDebugUtilsExtensionName);
    }
  }

  // Check if the required extensions are supported by the Vulkan
  // implementation.
  auto extensionProperties = context.enumerateInstanceExtensionProperties();
  auto unsupportedPropertyIt = std::ranges::find_if(
      requiredInstanceExtensions,
      [&extensionProperties](auto const& requiredExtension) {
        return std::ranges::none_of(
            extensionProperties,
            [requiredExtension](auto const& extensionProperty) {
              return strcmp(extensionProperty.extensionName,
                            requiredExtension) == 0;
            });
      });
  if (unsupportedPropertyIt != requiredInstanceExtensions.end()) {
    throw std::runtime_error("Required extension not supported: " +
                             std::string(*unsupportedPropertyIt));
  }

  vk::InstanceCreateInfo createInfo{};
  createInfo.setPApplicationInfo(&appInfo)
      .setEnabledLayerCount(static_cast<uint32_t>(requiredLayers.size()))
      .setPpEnabledLayerNames(requiredLayers.data())
      .setEnabledExtensionCount(
          static_cast<uint32_t>(requiredInstanceExtensions.size()))
      .setPpEnabledExtensionNames(requiredInstanceExtensions.data());

  instance = vk::raii::Instance(context, createInfo);
}

void EGP::VulkanRenderer::setupDebugMessenger() {
  if constexpr (enable_vulkan_validation) {
    vk::DebugUtilsMessageSeverityFlagsEXT severityFlags(
        vk::DebugUtilsMessageSeverityFlagBitsEXT::eWarning |
        vk::DebugUtilsMessageSeverityFlagBitsEXT::eError);
    vk::DebugUtilsMessageTypeFlagsEXT messageTypeFlags(
        vk::DebugUtilsMessageTypeFlagBitsEXT::eGeneral |
        vk::DebugUtilsMessageTypeFlagBitsEXT::ePerformance |
        vk::DebugUtilsMessageTypeFlagBitsEXT::eValidation);
    vk::DebugUtilsMessengerCreateInfoEXT debugUtilsMessengerCreateInfoEXT{};
    debugUtilsMessengerCreateInfoEXT.setMessageSeverity(severityFlags)
        .setMessageType(messageTypeFlags)
        .setPfnUserCallback(&debugCallback);

    debugMessenger =
        instance.createDebugUtilsMessengerEXT(debugUtilsMessengerCreateInfoEXT);
  }
}

void EGP::VulkanRenderer::pickPhysicalDevice() {
  std::vector<vk::raii::PhysicalDevice> physicalDevices =
      instance.enumeratePhysicalDevices();
  auto const devIter =
      std::ranges::find_if(physicalDevices, [&](auto const& physicalDevice) {
        return isDeviceSuitable(physicalDevice);
      });
  if (devIter == physicalDevices.end()) {
    throw std::runtime_error("failed to find a suitable GPU!");
  }
  m_physicalDevice = *devIter;
}

void EGP::VulkanRenderer::createLogicalDevice() {
  auto requiredDeviceExtensions = getRequiredDeviceExtensionsFunction();
  std::vector<vk::QueueFamilyProperties> queueFamilyProperties =
      m_physicalDevice.getQueueFamilyProperties();

  // get the first index into queueFamilyProperties which supports both graphics
  // and present
  uint32_t queueIndex = ~0;
  for (uint32_t qfpIndex = 0; qfpIndex < queueFamilyProperties.size();
       qfpIndex++) {
    if ((queueFamilyProperties[qfpIndex].queueFlags &
         vk::QueueFlagBits::eGraphics) &&
        m_physicalDevice.getSurfaceSupportKHR(qfpIndex, *m_surface)) {
      // found a queue family that supports both graphics and present
      queueIndex = qfpIndex;
      break;
    }
  }
  if (queueIndex == ~0) {
    throw std::runtime_error(
        "Could not find a queue for graphics and present -> terminating");
  }

  // query for Vulkan 1.3 features
  vk::StructureChain featureChain =
      vk::StructureChain<vk::PhysicalDeviceFeatures2,
                         vk::PhysicalDeviceVulkan11Features,
                         vk::PhysicalDeviceVulkan13Features,
                         vk::PhysicalDeviceExtendedDynamicStateFeaturesEXT>{};
  featureChain.get<vk::PhysicalDeviceVulkan11Features>()
      .setShaderDrawParameters(true);
  featureChain.get<vk::PhysicalDeviceVulkan13Features>().setDynamicRendering(
      true);
  featureChain.get<vk::PhysicalDeviceExtendedDynamicStateFeaturesEXT>()
      .setExtendedDynamicState(true);

  // create a Device
  constexpr float kQueuePriority = 0.5f;
  float queuePriority = kQueuePriority;
  vk::DeviceQueueCreateInfo deviceQueueCreateInfo{};
  deviceQueueCreateInfo.setQueueFamilyIndex(queueIndex)
      .setQueueCount(1)
      .setPQueuePriorities(&queuePriority);

  vk::DeviceCreateInfo deviceCreateInfo{};
  deviceCreateInfo.setPNext(&featureChain.get<vk::PhysicalDeviceFeatures2>())
      .setQueueCreateInfoCount(1)
      .setPQueueCreateInfos(&deviceQueueCreateInfo)
      .setEnabledExtensionCount(
          static_cast<uint32_t>(requiredDeviceExtensions.size()))
      .setPpEnabledExtensionNames(requiredDeviceExtensions.data());

  m_device = vk::raii::Device(m_physicalDevice, deviceCreateInfo);
  m_queueFamilyIndex = queueIndex;
  m_queue = vk::raii::Queue(m_device, queueIndex, 0);
}

void EGP::VulkanRenderer::createSwapChain() {
  vk::SurfaceCapabilitiesKHR surfaceCapabilities =
      m_physicalDevice.getSurfaceCapabilitiesKHR(*m_surface);
  m_swapChainExtent = chooseSwapExtent(surfaceCapabilities);
  uint32_t minImageCount = chooseSwapMinImageCount(surfaceCapabilities);

  std::vector<vk::SurfaceFormatKHR> availableFormats =
      m_physicalDevice.getSurfaceFormatsKHR(*m_surface);
  m_swapChainSurfaceFormat = chooseSwapSurfaceFormat(availableFormats);

  std::vector<vk::PresentModeKHR> availablePresentModes =
      m_physicalDevice.getSurfacePresentModesKHR(*m_surface);
  vk::PresentModeKHR presentMode = chooseSwapPresentMode(availablePresentModes);

  vk::SwapchainCreateInfoKHR swapChainCreateInfo{};
  swapChainCreateInfo.setSurface(*m_surface)
      .setMinImageCount(minImageCount)
      .setImageFormat(m_swapChainSurfaceFormat.format)
      .setImageColorSpace(m_swapChainSurfaceFormat.colorSpace)
      .setImageExtent(m_swapChainExtent)
      .setImageArrayLayers(1)
      .setImageUsage(vk::ImageUsageFlagBits::eColorAttachment)
      .setImageSharingMode(vk::SharingMode::eExclusive)
      .setPreTransform(surfaceCapabilities.currentTransform)
      .setCompositeAlpha(vk::CompositeAlphaFlagBitsKHR::eOpaque)
      .setPresentMode(presentMode)
      .setClipped(true);

  m_swapChain = vk::raii::SwapchainKHR(m_device, swapChainCreateInfo);
  m_swapChainImages = m_swapChain.getImages();
}

bool EGP::VulkanRenderer::isDeviceSuitable(
    vk::raii::PhysicalDevice const& physicalDevice) {
  // Check if the physicalDevice supports the Vulkan 1.3 API version
  bool supportsVulkan1_3 =
      physicalDevice.getProperties().apiVersion >= VK_API_VERSION_1_3;

  // Check if any of the queue families support both graphics and presentation
  // to our surface
  auto queueFamilies = physicalDevice.getQueueFamilyProperties();
  uint32_t qfpIndex = 0;
  bool supportsGraphicsAndPresent = std::ranges::any_of(
      queueFamilies, [&physicalDevice, &surface = this->m_surface,
                      &qfpIndex](auto const& qfp) {
        bool const suitable =
            (qfp.queueFlags & vk::QueueFlagBits::eGraphics) &&
            physicalDevice.getSurfaceSupportKHR(qfpIndex, *surface);
        qfpIndex++;
        return suitable;
      });

  // Check if all required physicalDevice extensions are available
  auto availableDeviceExtensions =
      physicalDevice.enumerateDeviceExtensionProperties();
  auto requiredDeviceExtensions = getRequiredDeviceExtensionsFunction();
  bool supportsAllRequiredExtensions = std::ranges::all_of(
      requiredDeviceExtensions,
      [&availableDeviceExtensions](auto const& requiredDeviceExtension) {
        return std::ranges::any_of(
            availableDeviceExtensions,
            [requiredDeviceExtension](auto const& availableDeviceExtension) {
              return strcmp(availableDeviceExtension.extensionName,
                            requiredDeviceExtension) == 0;
            });
      });

  // Check if the physicalDevice supports the required features
  auto features = physicalDevice.template getFeatures2<
      vk::PhysicalDeviceFeatures2, vk::PhysicalDeviceVulkan11Features,
      vk::PhysicalDeviceVulkan13Features,
      vk::PhysicalDeviceExtendedDynamicStateFeaturesEXT>();
  bool supportsRequiredFeatures =
      features.template get<vk::PhysicalDeviceVulkan11Features>()
          .shaderDrawParameters &&
      features.template get<vk::PhysicalDeviceVulkan13Features>()
          .dynamicRendering &&
      features.template get<vk::PhysicalDeviceExtendedDynamicStateFeaturesEXT>()
          .extendedDynamicState;

  // Return true if the physicalDevice meets all the criteria
  return supportsVulkan1_3 && supportsGraphicsAndPresent &&
         supportsAllRequiredExtensions && supportsRequiredFeatures;
}

void EGP::VulkanRenderer::createImageViews() {
  assert(m_swapChainImageViews.empty());

  vk::ImageViewCreateInfo imageViewCreateInfo{};
  imageViewCreateInfo.setViewType(vk::ImageViewType::e2D)
      .setFormat(m_swapChainSurfaceFormat.format)
      .setSubresourceRange({vk::ImageAspectFlagBits::eColor, 0, 1, 0, 1});

  for (auto& image : m_swapChainImages) {
    imageViewCreateInfo.image = image;
    m_swapChainImageViews.emplace_back(m_device, imageViewCreateInfo);
  }
}

EGP::VulkanRenderer& EGP::VulkanRenderer::initContextImpl() {
  createSurface();
  pickPhysicalDevice();
  createLogicalDevice();
  createSwapChain();
  createImageViews();
  m_swapChainImageInitialized.assign(m_swapChainImages.size(), false);
  createCommandResources();
  return *this;
}

EGP::VulkanRenderer& EGP::VulkanRenderer::setSurfaceImpl(
    vk::SurfaceKHR surface) {
  m_surface = vk::raii::SurfaceKHR(instance, surface);
  return *this;
}

EGP::VulkanFrame::VulkanFrame(VulkanRenderer& renderer,
                              vk::CommandBuffer commandBuffer,
                              std::uint32_t frameIndex,
                              std::uint32_t imageIndex, vk::Extent2D extent)
    : m_renderer(&renderer),
      m_commandBuffer(commandBuffer),
      m_frameIndex(frameIndex),
      m_imageIndex(imageIndex),
      m_rootClip(vk::Rect2D(vk::Offset2D{0, 0}, extent)) {
  if (extent.width != 0 && extent.height != 0) {
    m_commandBuffer.setScissor(0, m_rootClip);
  }
}

EGP::VulkanFrame::VulkanFrame(VulkanFrame&& other) noexcept
    : m_renderer(std::exchange(other.m_renderer, nullptr)),
      m_commandBuffer(
          std::exchange(other.m_commandBuffer, vk::CommandBuffer{})),
      m_frameIndex(other.m_frameIndex),
      m_imageIndex(other.m_imageIndex),
      m_rootClip(other.m_rootClip),
      m_clipStack(std::move(other.m_clipStack)),
      m_submitted(std::exchange(other.m_submitted, true)) {}

EGP::VulkanFrame& EGP::VulkanFrame::operator=(VulkanFrame&& other) noexcept {
  if (this == &other) return *this;
  if (!m_submitted) submitImpl();
  m_renderer = std::exchange(other.m_renderer, nullptr);
  m_commandBuffer = std::exchange(other.m_commandBuffer, vk::CommandBuffer{});
  m_frameIndex = other.m_frameIndex;
  m_imageIndex = other.m_imageIndex;
  m_rootClip = other.m_rootClip;
  m_clipStack = std::move(other.m_clipStack);
  m_submitted = std::exchange(other.m_submitted, true);
  return *this;
}

EGP::VulkanFrame::~VulkanFrame() noexcept {
  if (!m_submitted) submitImpl();
}

void EGP::VulkanFrame::clearImpl(ClearColor color) {
  if (m_rootClip.extent.width == 0 || m_rootClip.extent.height == 0 ||
      (!m_clipStack.empty() && m_clipStack.back().empty)) {
    return;
  }
  vk::ClearAttachment attachment{};
  attachment.setAspectMask(vk::ImageAspectFlagBits::eColor)
      .setColorAttachment(0)
      .setClearValue(vk::ClearValue{color});
  vk::ClearRect clearRect{};
  clearRect.setRect(m_clipStack.empty() ? m_rootClip : m_clipStack.back().rect)
      .setBaseArrayLayer(0)
      .setLayerCount(1);
  vkCmdClearAttachments(static_cast<VkCommandBuffer>(m_commandBuffer), 1,
                        reinterpret_cast<VkClearAttachment const*>(&attachment),
                        1, reinterpret_cast<VkClearRect const*>(&clearRect));
}

void EGP::VulkanFrame::pushClipImpl(ClipRect clip) {
  auto const& parent =
      m_clipStack.empty() ? m_rootClip : m_clipStack.back().rect;
  if (!m_clipStack.empty() && m_clipStack.back().empty) {
    m_clipStack.push_back({parent, true});
    return;
  }
  auto const parentRight =
      static_cast<std::int64_t>(parent.offset.x) + parent.extent.width;
  auto const parentBottom =
      static_cast<std::int64_t>(parent.offset.y) + parent.extent.height;
  auto const left = std::clamp<std::int64_t>(
      std::max<std::int64_t>(parent.offset.x, clip.offset.x), parent.offset.x,
      parentRight);
  auto const top = std::clamp<std::int64_t>(
      std::max<std::int64_t>(parent.offset.y, clip.offset.y), parent.offset.y,
      parentBottom);
  auto const right = std::min<std::int64_t>(
      parentRight,
      static_cast<std::int64_t>(clip.offset.x) + clip.extent.width);
  auto const bottom = std::min<std::int64_t>(
      parentBottom,
      static_cast<std::int64_t>(clip.offset.y) + clip.extent.height);
  if (right <= left || bottom <= top) {
    m_clipStack.push_back({parent, true});
    return;
  }
  ClipRect intersection{
      {static_cast<std::int32_t>(left), static_cast<std::int32_t>(top)},
      {static_cast<std::uint32_t>(right - left),
       static_cast<std::uint32_t>(bottom - top)}};
  m_clipStack.push_back({intersection, false});
  m_commandBuffer.setScissor(0, intersection);
}

void EGP::VulkanFrame::popClipImpl() {
  if (m_clipStack.empty()) {
    throw std::logic_error("Cannot pop the root frame clip");
  }
  m_clipStack.pop_back();
  if (m_clipStack.empty()) {
    if (m_rootClip.extent.width != 0 && m_rootClip.extent.height != 0) {
      m_commandBuffer.setScissor(0, m_rootClip);
    }
  } else if (!m_clipStack.back().empty) {
    m_commandBuffer.setScissor(0, m_clipStack.back().rect);
  }
}

void EGP::VulkanFrame::submitImpl() noexcept {
  if (m_submitted) return;
  m_submitted = true;
  if (m_renderer) m_renderer->submitFrameImpl(*this);
}

EGP::VulkanFrame EGP::VulkanRenderer::beginFrameImpl() {
  if (m_frameActive) {
    throw std::logic_error("A VulkanFrame is already active");
  }
  if (m_asyncFrameError) {
    auto const error = *m_asyncFrameError;
    if (m_asyncFrameErrorRecoverable) {
      m_asyncFrameError.reset();
      m_asyncFrameErrorRecoverable = false;
    }
    throw std::runtime_error("Asynchronous Vulkan frame operation failed: " +
                             vk::to_string(error));
  }
  if (m_swapChainNeedsRecreation) recreateSwapChain();

  auto const frameIndex = m_currentFrameIndex;
  VkDevice const device = static_cast<VkDevice>(*m_device);
  VkFence const fence = static_cast<VkFence>(*m_inFlightFences[frameIndex]);
  VkResult result = vkWaitForFences(device, 1, &fence, VK_TRUE, UINT64_MAX);
  if (result != VK_SUCCESS) {
    throw std::runtime_error("Failed waiting for the frame fence");
  }

  std::uint32_t imageIndex = 0;
  VkSemaphore const imageAvailable =
      static_cast<VkSemaphore>(*m_imageAvailableSemaphores[frameIndex]);
  result = vkAcquireNextImageKHR(
      device, static_cast<VkSwapchainKHR>(*m_swapChain), UINT64_MAX,
      imageAvailable, VK_NULL_HANDLE, &imageIndex);
  if (result == VK_ERROR_OUT_OF_DATE_KHR) {
    m_swapChainNeedsRecreation = true;
    throw std::runtime_error("Swapchain became out of date while acquiring");
  }
  if (result != VK_SUCCESS && result != VK_SUBOPTIMAL_KHR) {
    throw std::runtime_error("Failed to acquire a swapchain image");
  }
  if (result == VK_SUBOPTIMAL_KHR) m_swapChainNeedsRecreation = true;

  result = vkResetFences(device, 1, &fence);
  if (result != VK_SUCCESS) {
    throw std::runtime_error("Failed to reset the frame fence");
  }

  m_commandBuffers[frameIndex].reset();
  m_commandBuffers[frameIndex].begin({});
  VkCommandBuffer const commandBuffer =
      static_cast<VkCommandBuffer>(*m_commandBuffers[frameIndex]);
  VkImageMemoryBarrier toColorAttachment{
      VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER};
  toColorAttachment.srcAccessMask = 0;
  toColorAttachment.dstAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;
  toColorAttachment.oldLayout = m_swapChainImageInitialized[imageIndex]
                                    ? VK_IMAGE_LAYOUT_PRESENT_SRC_KHR
                                    : VK_IMAGE_LAYOUT_UNDEFINED;
  toColorAttachment.newLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
  toColorAttachment.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
  toColorAttachment.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
  toColorAttachment.image = static_cast<VkImage>(m_swapChainImages[imageIndex]);
  toColorAttachment.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};
  vkCmdPipelineBarrier(commandBuffer, VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT,
                       VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT, 0, 0,
                       nullptr, 0, nullptr, 1, &toColorAttachment);

  vk::ClearColorValue clearColor{};
  clearColor.float32[3] = 1.0f;
  vk::RenderingAttachmentInfo colorAttachment{};
  colorAttachment.setImageView(*m_swapChainImageViews[imageIndex])
      .setImageLayout(vk::ImageLayout::eColorAttachmentOptimal)
      .setLoadOp(vk::AttachmentLoadOp::eClear)
      .setStoreOp(vk::AttachmentStoreOp::eStore)
      .setClearValue(vk::ClearValue{clearColor});
  vk::RenderingInfo renderingInfo{};
  renderingInfo.setRenderArea({{0, 0}, m_swapChainExtent})
      .setLayerCount(1)
      .setColorAttachmentCount(1)
      .setPColorAttachments(&colorAttachment);
  m_commandBuffers[frameIndex].beginRendering(renderingInfo);
  m_swapChainImageInitialized[imageIndex] = true;

  VulkanFrame frame(*this, *m_commandBuffers[frameIndex], frameIndex,
                    imageIndex, m_swapChainExtent);
  m_frameActive = true;
  return frame;
}

void EGP::VulkanRenderer::submitFrameImpl(VulkanFrame& frame) noexcept {
  m_frameActive = false;
  VkCommandBuffer const commandBuffer =
      static_cast<VkCommandBuffer>(frame.m_commandBuffer);
  VkSemaphore const waitSemaphore =
      static_cast<VkSemaphore>(*m_imageAvailableSemaphores[frame.m_frameIndex]);
  VkPipelineStageFlags const waitStage =
      VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
  VkFence const fence =
      static_cast<VkFence>(*m_inFlightFences[frame.m_frameIndex]);
  auto recoverFailedSubmission = [&](VkResult frameError) noexcept {
    VkSubmitInfo recoveryInfo{VK_STRUCTURE_TYPE_SUBMIT_INFO};
    recoveryInfo.waitSemaphoreCount = 1;
    recoveryInfo.pWaitSemaphores = &waitSemaphore;
    recoveryInfo.pWaitDstStageMask = &waitStage;
    VkResult const recoveryResult =
        vkQueueSubmit(static_cast<VkQueue>(*m_queue), 1, &recoveryInfo, fence);
    m_asyncFrameError = static_cast<vk::Result>(
        recoveryResult == VK_SUCCESS ? frameError : recoveryResult);
    if (recoveryResult == VK_SUCCESS) {
      m_swapChainNeedsRecreation = true;
      m_asyncFrameErrorRecoverable = true;
    } else {
      m_asyncFrameErrorRecoverable = false;
    }
    m_currentFrameIndex = (frame.m_frameIndex + 1) % kMaxFramesInFlight;
  };

  vkCmdEndRendering(commandBuffer);
  VkImageMemoryBarrier toPresent{VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER};
  toPresent.srcAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;
  toPresent.dstAccessMask = 0;
  toPresent.oldLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
  toPresent.newLayout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;
  toPresent.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
  toPresent.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
  toPresent.image = static_cast<VkImage>(m_swapChainImages[frame.m_imageIndex]);
  toPresent.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};
  vkCmdPipelineBarrier(commandBuffer,
                       VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT,
                       VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT, 0, 0, nullptr, 0,
                       nullptr, 1, &toPresent);

  VkResult result = vkEndCommandBuffer(commandBuffer);
  if (result != VK_SUCCESS) {
    recoverFailedSubmission(result);
    return;
  }

  VkSemaphore const signalSemaphore =
      static_cast<VkSemaphore>(*m_renderFinishedSemaphores[frame.m_frameIndex]);
  VkSubmitInfo submitInfo{VK_STRUCTURE_TYPE_SUBMIT_INFO};
  submitInfo.waitSemaphoreCount = 1;
  submitInfo.pWaitSemaphores = &waitSemaphore;
  submitInfo.pWaitDstStageMask = &waitStage;
  submitInfo.commandBufferCount = 1;
  submitInfo.pCommandBuffers = &commandBuffer;
  submitInfo.signalSemaphoreCount = 1;
  submitInfo.pSignalSemaphores = &signalSemaphore;
  result = vkQueueSubmit(static_cast<VkQueue>(*m_queue), 1, &submitInfo, fence);
  if (result != VK_SUCCESS) {
    recoverFailedSubmission(result);
    return;
  }

  VkSwapchainKHR const swapChain = static_cast<VkSwapchainKHR>(*m_swapChain);
  VkPresentInfoKHR presentInfo{VK_STRUCTURE_TYPE_PRESENT_INFO_KHR};
  presentInfo.waitSemaphoreCount = 1;
  presentInfo.pWaitSemaphores = &signalSemaphore;
  presentInfo.swapchainCount = 1;
  presentInfo.pSwapchains = &swapChain;
  presentInfo.pImageIndices = &frame.m_imageIndex;
  result = vkQueuePresentKHR(static_cast<VkQueue>(*m_queue), &presentInfo);
  if (result == VK_ERROR_OUT_OF_DATE_KHR || result == VK_SUBOPTIMAL_KHR) {
    m_swapChainNeedsRecreation = true;
  } else if (result != VK_SUCCESS) {
    m_asyncFrameError = static_cast<vk::Result>(result);
    m_asyncFrameErrorRecoverable = false;
  }
  m_currentFrameIndex = (frame.m_frameIndex + 1) % kMaxFramesInFlight;
}

void EGP::VulkanRenderer::createCommandResources() {
  vk::CommandPoolCreateInfo poolInfo{};
  poolInfo.setFlags(vk::CommandPoolCreateFlagBits::eResetCommandBuffer)
      .setQueueFamilyIndex(m_queueFamilyIndex);
  m_commandPool = vk::raii::CommandPool(m_device, poolInfo);

  vk::CommandBufferAllocateInfo allocateInfo{};
  allocateInfo.setCommandPool(*m_commandPool)
      .setLevel(vk::CommandBufferLevel::ePrimary)
      .setCommandBufferCount(kMaxFramesInFlight);
  m_commandBuffers = m_device.allocateCommandBuffers(allocateInfo);

  vk::SemaphoreCreateInfo semaphoreInfo{};
  vk::FenceCreateInfo fenceInfo{};
  fenceInfo.setFlags(vk::FenceCreateFlagBits::eSignaled);
  for (std::uint32_t i = 0; i < kMaxFramesInFlight; ++i) {
    m_imageAvailableSemaphores.emplace_back(m_device, semaphoreInfo);
    m_renderFinishedSemaphores.emplace_back(m_device, semaphoreInfo);
    m_inFlightFences.emplace_back(m_device, fenceInfo);
  }
}

void EGP::VulkanRenderer::recreateSwapChain() {
  m_device.waitIdle();
  m_swapChainImageViews.clear();
  m_swapChain = nullptr;
  createSwapChain();
  createImageViews();
  m_swapChainImageInitialized.assign(m_swapChainImages.size(), false);
  m_swapChainNeedsRecreation = false;
}

vk::SurfaceFormatKHR EGP::VulkanRenderer::chooseSwapSurfaceFormat(
    const std::vector<vk::SurfaceFormatKHR>& availableFormats) {
  {
    assert(!availableFormats.empty());
    const auto formatIt =
        std::ranges::find_if(availableFormats, [](const auto& format) {
          return format.format == vk::Format::eB8G8R8A8Srgb &&
                 format.colorSpace == vk::ColorSpaceKHR::eSrgbNonlinear;
        });
    return formatIt != availableFormats.end() ? *formatIt : availableFormats[0];
  }
}

vk::Extent2D EGP::VulkanRenderer::chooseSwapExtent(
    vk::SurfaceCapabilitiesKHR const& capabilities) {
  if (capabilities.currentExtent.width !=
      std::numeric_limits<uint32_t>::max()) {
    return capabilities.currentExtent;
  }
  auto [width, height] = getFramebufferSizeFunction();

  return {std::clamp<uint32_t>(width, capabilities.minImageExtent.width,
                               capabilities.maxImageExtent.width),
          std::clamp<uint32_t>(height, capabilities.minImageExtent.height,
                               capabilities.maxImageExtent.height)};
}

vk::PresentModeKHR EGP::VulkanRenderer::chooseSwapPresentMode(
    std::vector<vk::PresentModeKHR> const& availablePresentModes) {
  assert(std::ranges::any_of(availablePresentModes, [](auto presentMode) {
    return presentMode == vk::PresentModeKHR::eFifo;
  }));
  return std::ranges::any_of(availablePresentModes,
                             [](const vk::PresentModeKHR value) {
                               return vk::PresentModeKHR::eMailbox == value;
                             })
             ? vk::PresentModeKHR::eMailbox
             : vk::PresentModeKHR::eFifo;
}

uint32_t EGP::VulkanRenderer::chooseSwapMinImageCount(
    vk::SurfaceCapabilitiesKHR const& surfaceCapabilities) {
  auto minImageCount = std::max(3u, surfaceCapabilities.minImageCount);
  if ((0 < surfaceCapabilities.maxImageCount) &&
      (surfaceCapabilities.maxImageCount < minImageCount)) {
    minImageCount = surfaceCapabilities.maxImageCount;
  }
  return minImageCount;
}

EGP::VulkanRenderer::VulkanRenderer(
    std::function<std::pair<std::uint32_t, std::uint32_t>()> getFramebufferSize,
    std::function<vk::SurfaceKHR()> getSurface) {
  if (!instanceInitialized.load(std::memory_order_acquire)) {
    throw std::runtime_error(
        "VulkanRenderer instance must be initialized before creating an "
        "instance of VulkanRenderer.\n"
        "e.g. call VulkanRenderer::makeInstance function");
  }
  getFramebufferSizeFunction = std::move(getFramebufferSize);
  getSurfaceFunction = std::move(getSurface);
}

EGP::VulkanRenderer::~VulkanRenderer() noexcept {
  VkDevice const device = static_cast<VkDevice>(*m_device);
  if (device == VK_NULL_HANDLE) return;
  VkResult const result = vkDeviceWaitIdle(device);
  if (result != VK_SUCCESS) {
    std::cerr << "Failed waiting for Vulkan device before destruction: "
              << vk::to_string(static_cast<vk::Result>(result)) << std::endl;
  }
}

void EGP::VulkanRenderer::makeInstance(
    std::function<std::vector<const char*>()> getRequiredInstanceExtensions,
    std::function<std::vector<const char*>()> getRequiredDeviceExtensions) {
  std::call_once(instanceInitFlag, [&getRequiredInstanceExtensions,
                                    &getRequiredDeviceExtensions]() {
    getRequiredDeviceExtensionsFunction =
        std::move(getRequiredDeviceExtensions);
    getRequiredInstanceExtensionsFunction =
        std::move(getRequiredInstanceExtensions);
    createInstance();
    setupDebugMessenger();
    instanceInitialized.store(true, std::memory_order_release);
  });
}

void EGP::VulkanRenderer::createSurface() {
  vk::SurfaceKHR surface = getSurfaceFunction();
  m_surface = vk::raii::SurfaceKHR(instance, surface);
}
