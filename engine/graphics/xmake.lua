includes("VulkanRenderer")
includes("window")

target("EGP_graphics")
    set_kind("phony")
    add_deps("EGP_VulkanRenderer", "EGP_window")
    set_default(false)
