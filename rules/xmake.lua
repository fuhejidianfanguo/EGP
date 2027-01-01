rule("windows.codepage")

    on_load(function (target)
        if is_plat("windows") then
            target:add("cxxflags", "/utf-8", {tools = {"cl"}})
        end
    end)
rule_end()
