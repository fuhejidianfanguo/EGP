includes("graphics")

target("EGP_engine")
    set_kind("static")
    add_rules("@addon/egp/windows.codepage")
    add_files("src/**.cpp")
    add_headerfiles("include/(EGP/**.hpp)")
    add_includedirs("include", {public = true})
    add_deps("EGP_core", "EGP_graphics", "EGP_VulkanRenderer", "EGP_window")
