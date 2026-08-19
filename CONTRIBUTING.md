# Contributing

Thank you for helping improve Starfield Adaptive HUD. Native UI changes can be
sensitive to runtime and interface updates, so small, evidence-backed changes
are easiest to review and safest for players.

## Before opening an issue

- Use the current release DLL and INI together.
- Confirm Starfield, SFSE, and Address Library versions match the requirements.
- Check `Documents/My Games/Starfield/SFSE/Logs/Starfield Adaptive HUD.log`.
- Test with the default INI.
- Temporarily disable other HUD or interface mods when investigating conflicts.

Bug reports should include reproduction steps, expected and actual behavior,
runtime versions, relevant log lines, the active INI, and whether the issue is
specific to ground, ship, combat, or a particular menu.

## Pull requests

1. Fork the repository and create a focused branch.
2. Initialize dependencies with `git submodule update --init --recursive`.
3. Build in `releasedbg` mode and resolve all compiler warnings.
4. Preserve fail-closed validation for runtime-specific hooks and fail-open
   behavior for unknown Scaleform layouts.
5. Keep Scaleform mutations on the validated main/UI update path.
6. Test ground HUD, ship HUD, notifications, subtitles, interaction prompts,
   combat transitions, text entry, and repeated hotkey toggles.
7. Update the README and changelog when behavior or configuration changes.

Do not commit compiled DLLs, PDBs, crash dumps, release archives, local paths,
or user-specific configuration.

By contributing, you agree that your contribution is licensed under the same
GPL-3.0-or-later terms as the project.
