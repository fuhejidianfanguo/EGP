target("EGP_test")
    set_kind("binary")
    add_rules("@addon/egp/windows.codepage")
    add_files("src/**.cpp")
    add_deps("EGP_common", "EGP_engine")
    add_packages("gtest", {public = true})
    add_links("gtest", "gtest_main")

    if is_plat("mingw") then
        add_links("stdc++exp")
        add_ldflags("-static-libgcc", "-static-libstdc++", {force = true})
    end

    if is_plat("windows") then
        add_ldflags("/subsystem:console", {force = true})
    end

    add_tests("default")
