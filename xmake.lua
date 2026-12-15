set_xmakever("3.0.0")
set_project("LocationHUD")
set_version("10.0.0")
set_arch("x64")
set_languages("c++23")
set_warnings("allextra")
set_encodings("utf-8")

add_rules("mode.releasedbg")

includes("lib/commonlibsse-ng")

-- One DLL for Skyrim SE, AE (all 1.6.x) and VR: runtimes are all on in CommonLib,
-- Address Library resolves offsets at load time.
target("LocationHUD")
    set_kind("shared")
    add_deps("commonlibsse-ng")
    add_rules("commonlibsse-ng.plugin", {
        name = "LocationHUD",
        author = "RandomKid24",
        description = "Shows discovered / visited location notifications"
    })
    add_files("src/*.cpp")
