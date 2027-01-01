#pragma once

namespace EGP::config {

#ifdef NDEBUG
inline constexpr bool is_debug = false;
#else
inline constexpr bool is_debug = true;
#endif

#ifdef ENABLE_VULKAN_VALIDATION
inline constexpr bool enable_vulkan_validation = true;
#else
inline constexpr bool enable_vulkan_validation = false;
#endif

}  // namespace EGP::config
