rule("windows.codepage")
    on_config(function (target)
        if is_plat("windows") then
            target:add("cxxflags", "/utf-8", {tools = {"cl"}})
        end
    end)
rule_end()
