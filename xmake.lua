set_project("EGP")
set_version("0.0.1")

set_languages("cxx23")

add_rules("mode.debug", "mode.release")

local windows_codepage

rule("windows.codepage")
    on_load(function (target)
        if is_plat("windows") then
            if not windows_codepage then
                local output = os.iorun("cmd /c chcp")
                windows_codepage = output and output:match("(%d+)")
                if not windows_codepage then
                    raise("failed to determine the active Windows code page")
                end
            end
            if windows_codepage ~= "936" then
                target:add("cxxflags", "/utf-8", {tools = {"cl"}})
            end
        end
    end)
rule_end()

add_requires("gtest", "glslang", "nlohmann_json")
add_requires("opencv", {
    configs = {
        eigen = false,
        ffmpeg = false,
        jpeg = true,
        opengl = false,
        png = true,
        protobuf = false,
        quirc = false,
        tiff = true,
        webp = false
    }
})
add_requires("sfml 3.x", {
    configs = {
        audio = false,
        graphics = false,
        main = false,
        network = false,
        window = true
    }
})
add_requires("shaderc")
add_requires("spirv-headers")
add_requires("spirv-tools")
add_requires("vulkan-headers")
add_requires("vulkan-loader")

includes("common")
includes("core")
includes("engine")
includes("ui")
includes("app")
