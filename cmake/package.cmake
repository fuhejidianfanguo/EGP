find_package(Vulkan REQUIRED)
find_package(SFML 3 CONFIG REQUIRED COMPONENTS System Window)
find_package(OpenCV CONFIG REQUIRED COMPONENTS core imgproc imgcodecs)

add_library(EGP_Vulkan INTERFACE)
add_library(EGP::Vulkan ALIAS EGP_Vulkan)
target_link_libraries(EGP_Vulkan INTERFACE Vulkan::Vulkan)
target_compile_definitions(EGP_Vulkan INTERFACE EGP_VULKAN_FOUND)

add_library(EGP_SFML INTERFACE)
add_library(EGP::SFML ALIAS EGP_SFML)
target_link_libraries(EGP_SFML INTERFACE SFML::System SFML::Window)

add_library(EGP_OPENCV INTERFACE)
add_library(EGP::OpenCV ALIAS EGP_OPENCV)
target_link_libraries(
    EGP_OPENCV
    INTERFACE opencv_core opencv_imgproc opencv_imgcodecs
)
target_include_directories(EGP_OPENCV INTERFACE ${OpenCV_INCLUDE_DIRS})
