target("EGP_app")
    set_kind("binary")
    add_rules("windows.codepage")
    add_files("main.cpp", "src/**.cpp")
    add_deps("EGP_core", "EGP_ui", "EGP_engine")

    if is_plat("mingw") then
        add_links("stdc++exp")
        add_ldflags("-static-libgcc", "-static-libstdc++", {force = true})
    end

    if is_mode("release") then
        if is_plat("mingw") then
            add_ldflags("-mwindows", {force = true})
        elseif is_plat("windows") then
            add_ldflags("/SUBSYSTEM:WINDOWS", "/ENTRY:mainCRTStartup", {force = true})
        end
    end
