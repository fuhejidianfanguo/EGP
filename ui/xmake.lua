target("EGP_ui")
    set_kind("static")
    add_files("src/**.cpp")
    add_deps("EGP_core", "EGP_graphics", "EGP_VulkanRenderer", "EGP_window")
