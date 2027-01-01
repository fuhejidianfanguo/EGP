set_project("EGP")
set_version("0.0.1")

set_languages("cxx23")

add_rules("mode.debug", "mode.release")

option("vulkan_validation")
    set_default(false)
    set_description("Enable Vulkan validation layers")
    
includes("rules")
includes("packages")

includes("common")
includes("core")
includes("engine")
includes("ui")
includes("test")
