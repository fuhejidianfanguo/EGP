local windows_codepage

rule("windows.codepage")

    on_load(function (target)
    local windows_codepage
        if is_plat("windows") then
            if not windows_codepage then
                local output = os.iorun("cmd /c chcp")
                windows_codepage = output and output:match("(%d+)")
                if not windows_codepage then
                    raise("failed to determine the active Windows code page")
                end
            end
            if windows_codepage ~= "936" then
                target:add("cxxflags", "/utf-8", {tools = {"cl"}})
            end
        end
    end)
rule_end()
