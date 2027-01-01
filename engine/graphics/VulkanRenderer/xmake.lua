target("EGP_VulkanRenderer")
    set_kind("static")
    add_packages("vulkan-headers", {public = true})
    add_packages("vulkan-loader")
    if has_config("vulkan_validation") then
        add_packages("vulkan-validationlayers")
    end
    add_deps("EGP_core", "EGP_common")
    add_rules("@addon/egp/windows.codepage")
    add_files("src/**.cpp")
    add_headerfiles("include/(EGP/**.hpp)")
    add_includedirs("include", {public = true})
    
    
