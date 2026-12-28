includes("graphics")

target("EGP_engine")
    set_kind("static")
    add_rules("windows.codepage")
    add_files("src/**.cpp")
    add_headerfiles("include/(EGP/**.hpp)")
    add_includedirs("include", {public = true})
    add_deps("EGP_core", "EGP_graphics", "EGP_VulkanRenderer", "EGP_window")
