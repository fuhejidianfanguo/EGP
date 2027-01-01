set_project("EGP")
set_version("0.0.1")

set_languages("cxx23")

add_rules("mode.debug", "mode.release")
    
includes("options")
includes("rules")
includes("packages")

includes("common")
includes("core")
includes("engine")
includes("ui")
includes("test")
