<div align="center">

# Starfield Adaptive HUD

**A focused, combat-aware HUD toggle for Starfield.**

![Version](https://img.shields.io/badge/version-1.0.0-6f5cff?style=flat-square)
![Starfield](https://img.shields.io/badge/Starfield-1.16.244-1f6f8b?style=flat-square)
![SFSE](https://img.shields.io/badge/SFSE-0.2.21-2d9d78?style=flat-square)
![License](https://img.shields.io/badge/license-GPL--3.0--or--later-blue?style=flat-square)

</div>

Starfield Adaptive HUD hides distracting HUD widgets until they are needed.
Press a configurable key to reveal or hide the interface, let combat bring it
back automatically, and decide whether notifications or interaction prompts
should remain visible.

The plugin does not close HUD menus. It changes only the alpha of selected
Scaleform display objects, allowing Starfield's data models, animations, and
notification queues to continue running normally.

## Highlights

- HUD hidden by default
- Configurable show/hide hotkey (`X` by default)
- Automatic HUD visibility during combat and searching
- Restoration of the previous manual state when combat ends
- Notifications and subtitles preserved by default
- Interaction prompts and Quick Container content preserved by default
- Separate support for ground and ship HUD menus
- Hotkey suppression while the console or text-input menu is open
- No save-game data and no Papyrus dependency

## Default behavior

| Situation | Result |
| --- | --- |
| Game/UI becomes available | HUD starts hidden |
| Press `X` | HUD becomes visible |
| Press `X` again | HUD becomes hidden |
| Enter combat while hidden | HUD becomes temporarily visible |
| Combat/searching ends | Previous manual visibility is restored |
| Notification appears while hidden | Remains visible |
| Look at an interactive object | Prompt and object information remain visible |
| Type in console or a text field | Toggle key is ignored |

Pressing the hotkey during combat always takes immediate effect. The automatic
combat override will not take over again until the next combat encounter.

## Preserved interaction elements

With the default `KeepInteractionPromptsVisible=1`, the ground HUD keeps the
complete `RolloverWidget_mc` branch under the game's control. This includes:

- Use, open, talk, and other activation prompts
- Object and door information
- Quick Container lists and item cards
- Contextual rollover buttons

Ship alerts belong to `SpaceshipHudMenu` and follow the ship HUD. General
notifications and subtitles belong to `HUDMessagesMenu` and can remain visible
independently.

## Requirements

- Starfield 1.16.244 (Steam)
- [Starfield Script Extender 0.2.21](https://sfse.silverlock.org/)
- [Address Library for SFSE Plugins](https://www.nexusmods.com/starfield/mods/3256)

The plugin is runtime-specific and supports the Steam version of Starfield.
Xbox, Microsoft Store, and Game Pass builds are not supported by SFSE.

## Installation

Install the Nexus release with a mod manager or copy its `Data` directory into
the Starfield game directory:

```text
Data/
└── SFSE/
    └── Plugins/
        ├── StarfieldAdaptiveHUD.dll
        └── StarfieldAdaptiveHUD.ini
```

Launch Starfield through `sfse_loader.exe`.

> [!WARNING]
> Remove the old pre-release `StarfieldImmersiveHUD.dll` and
> `StarfieldImmersiveHUD.ini` before installing version 1.0.0. Never load the
> old and renamed plugins together.

## Configuration

Edit `Data/SFSE/Plugins/StarfieldAdaptiveHUD.ini` before starting the game.
The configuration is read once during plugin startup.

```ini
[Controls]
ToggleKey=X

[Behavior]
StartHidden=1
ShowHUDInCombat=1
HideNotificationsWithHUD=0
KeepInteractionPromptsVisible=1
```

### `ToggleKey`

Accepts:

- Letters `A` through `Z`
- Digits `0` through `9`
- `F1` through `F24`
- `NUMPAD0` through `NUMPAD9`
- Common names such as `SPACE`, `ENTER`, `TAB`, `HOME`, `END`, `INSERT`,
  `DELETE`, `PAGEUP`, and `PAGEDOWN`
- Windows virtual-key codes such as `0x58`

### Behavior options

| Setting | Default | Description |
| --- | :---: | --- |
| `StartHidden` | `1` | Starts with HUD widgets hidden |
| `ShowHUDInCombat` | `1` | Temporarily reveals a hidden HUD during combat/searching |
| `HideNotificationsWithHUD` | `0` | When enabled, notifications and subtitles follow HUD visibility |
| `KeepInteractionPromptsVisible` | `1` | Keeps ground interaction and rollover content visible |

## Compatibility

Starfield Adaptive HUD manages:

- `HUDMenu`
- `HUDMessagesMenu` when configured
- `SpaceshipHudMenu`

The plugin deliberately leaves notifications untouched when
`HideNotificationsWithHUD=0`. When interaction preservation is enabled, it
requires `RolloverWidget_mc` to remain a direct child of the ground HUD root.
If an interface update or another HUD mod changes that layout, the plugin fails
open, logs a warning, and retries instead of hiding interaction prompts by
mistake.

Mods that replace or heavily restructure the same Scaleform menus may require
compatibility work. The plugin does not write to saves and can be removed after
restoring the HUD to visible.

## Diagnostics

The plugin log is written to:

```text
Documents/My Games/Starfield/SFSE/Logs/Starfield Adaptive HUD.log
```

Useful messages include configuration parsing, hook validation, combat sink
registration, hotkey toggles, visibility changes, and fail-open UI retries.

## Technical design

- Two direct `UI_AdvanceActiveMenus` call sites are validated before patching.
- Scaleform changes run after Starfield advances active menus.
- Player combat transitions are received from `TESCombatEvent`.
- The combat callback publishes state only; it never mutates Scaleform.
- HUD menus and display objects are reacquired instead of retained across menu
  rebuilds.
- Runtime-specific addresses are pinned to Starfield 1.16.244.

## Building

### Prerequisites

- Windows 10 or 11
- Visual Studio 2022 with the Desktop development with C++ workload
- [XMake 3.0 or newer](https://xmake.io/)
- Git with submodule support

Clone recursively so the pinned CommonLibSF dependency and its dependencies
are available:

```powershell
git clone --recurse-submodules https://github.com/choboworks/Starfield-Adaptive-HUD.git
cd Starfield-Adaptive-HUD
xmake f -m releasedbg
xmake
```

The installable DLL and default INI are assembled under:

```text
build/package/Data/SFSE/Plugins/
```

## Repository layout

```text
.
├── lib/commonlibsf/              # Pinned Git submodule
├── package/Data/SFSE/Plugins/    # Default INI
├── src/                          # SFSE plugin source
├── xmake.lua                     # Build definition
└── README.md
```

## Contributing

Bug reports and focused pull requests are welcome. Please read
[CONTRIBUTING.md](CONTRIBUTING.md) before contributing. For security-sensitive
issues, follow [SECURITY.md](SECURITY.md).

## License

Copyright © 2026 ChoboWorks. The original plugin source is available under the
GNU General Public License v3.0 or later. CommonLibSF is used under its own GPL
terms and modding exceptions. See [LICENSE](LICENSE), [NOTICE.md](NOTICE.md),
and [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).

Starfield and related names are trademarks of Bethesda Softworks LLC. This
project is community-made and is not affiliated with or endorsed by Bethesda.
