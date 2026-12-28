target("EGP_common")
    set_kind("headeronly")
    add_headerfiles("include/(EGP/**.hpp)")
    add_includedirs("include", {public = true})
