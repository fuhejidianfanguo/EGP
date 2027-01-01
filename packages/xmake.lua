add_requires("glslang 1.4.335+0")
add_requires("nlohmann_json v3.12.0")
add_requires("gtest v1.18.0", {configs = {main = true}})
add_requires("sfml 3.0.1", {
    configs = {
        audio = false,
        graphics = false,
        main = false,
        network = false,
        window = true
    }
})
add_requires("shaderc v2024.1")
add_requires("spirv-headers 1.4.335+0")
add_requires("spirv-tools 1.4.335+0")
add_requires("vulkan-headers 1.4.335+0")
add_requires("vulkan-loader 1.4.335+0")
add_requires("glm 1.0.3")

if has_config("vulkan_validation") then
    add_requires("vulkan-validationlayers 1.4.335+0")
end