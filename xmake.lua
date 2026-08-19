-- Include the pinned CommonLibSF dependency.
includes("lib/commonlibsf")

set_project("StarfieldAdaptiveHUD")
set_version("1.0.0")
set_license("GPL-3.0-or-later")
set_languages("c++23")
set_warnings("allextra")
set_encodings("utf-8")
set_policy("package.install_only", true)

add_rules("mode.debug", "mode.releasedbg")
add_rules("plugin.vsxmake.autoupdate")

target("StarfieldAdaptiveHUD")
    add_rules("commonlibsf.plugin", {
        name = "Starfield Adaptive HUD",
        author = "ChoboWorks",
        description = "Toggle Starfield HUD widgets with adaptive combat visibility",
        options = {
            address_library = true,
            sig_scanning = false,
            no_struct_use = false,
            layout_dependent = true
        }
    })

    add_files("src/**.cpp")
    add_headerfiles("src/**.h")
    add_includedirs("src")
    set_pcxxheader("src/pch.h")

    add_installfiles("package/Data/SFSE/Plugins/StarfieldAdaptiveHUD.ini", {
        prefixdir = "SFSE/Plugins"
    })

    after_build(function(target)
        local plugin_dir = path.join(
            os.projectdir(),
            "build",
            "package",
            "Data",
            "SFSE",
            "Plugins"
        )

        os.mkdir(plugin_dir)
        os.cp(target:targetfile(), plugin_dir)
        os.cp(
            path.join(
                os.projectdir(),
                "package",
                "Data",
                "SFSE",
                "Plugins",
                "StarfieldAdaptiveHUD.ini"
            ),
            plugin_dir
        )
    end)
