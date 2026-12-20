#include <EGP/VulkanRenderer.hpp>

namespace {

using namespace EGP::config;

std::vector<const char*> requiredDeviceExtension = {
    vk::KHRSwapchainExtensionName};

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
  if (is_debug) {
    requiredLayers.assign(validationLayers.begin(), validationLayers.end());
  }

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

  // Get the required extensions.
  auto requiredExtensions = getRequiredDeviceExtensionsFunction();

  // Check if the required extensions are supported by the Vulkan
  // implementation.
  auto extensionProperties = context.enumerateInstanceExtensionProperties();
  auto unsupportedPropertyIt = std::ranges::find_if(
      requiredExtensions,
      [&extensionProperties](auto const& requiredExtension) {
        return std::ranges::none_of(
            extensionProperties,
            [requiredExtension](auto const& extensionProperty) {
              return strcmp(extensionProperty.extensionName,
                            requiredExtension) == 0;
            });
      });
  if (unsupportedPropertyIt != requiredExtensions.end()) {
    throw std::runtime_error("Required extension not supported: " +
                             std::string(*unsupportedPropertyIt));
  }

  vk::InstanceCreateInfo createInfo{};
  createInfo.setPApplicationInfo(&appInfo)
      .setEnabledLayerCount(static_cast<uint32_t>(requiredLayers.size()))
      .setPpEnabledLayerNames(requiredLayers.data())
      .setEnabledExtensionCount(
          static_cast<uint32_t>(requiredExtensions.size()))
      .setPpEnabledExtensionNames(requiredExtensions.data());

  instance = vk::raii::Instance(context, createInfo);
}

void EGP::VulkanRenderer::setupDebugMessenger() {
  if (!is_debug) return;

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
  float queuePriority = 0.5f;
  vk::DeviceQueueCreateInfo deviceQueueCreateInfo{};
  deviceQueueCreateInfo.setQueueFamilyIndex(queueIndex)
      .setQueueCount(1)
      .setPQueuePriorities(&queuePriority);

  vk::DeviceCreateInfo deviceCreateInfo{};
  deviceCreateInfo.setPNext(&featureChain.get<vk::PhysicalDeviceFeatures2>())
      .setQueueCreateInfoCount(1)
      .setPQueueCreateInfos(&deviceQueueCreateInfo)
      .setEnabledExtensionCount(
          static_cast<uint32_t>(requiredDeviceExtension.size()))
      .setPpEnabledExtensionNames(requiredDeviceExtension.data());

  m_device = vk::raii::Device(m_physicalDevice, deviceCreateInfo);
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
  bool supportsAllRequiredExtensions = std::ranges::all_of(
      requiredDeviceExtension,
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
  return *this;
}

EGP::VulkanRenderer& EGP::VulkanRenderer::setSurfaceImpl(
    vk::SurfaceKHR surface) {
  m_surface = vk::raii::SurfaceKHR(instance, surface);
  return *this;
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

void EGP::VulkanRenderer::makeInstance(
    std::function<const std::vector<const char*>()>
        getRequiredDeviceExtensions) {
  std::call_once(instanceInitFlag, [&getRequiredDeviceExtensions]() {
    getRequiredDeviceExtensionsFunction =
        std::move(getRequiredDeviceExtensions);
    createInstance();
    setupDebugMessenger();
    instanceInitialized.store(true, std::memory_order_release);
    ;
  });
}

void EGP::VulkanRenderer::createSurface() {
  vk::SurfaceKHR surface = getSurfaceFunction();
  m_surface = vk::raii::SurfaceKHR(instance, surface);
}
