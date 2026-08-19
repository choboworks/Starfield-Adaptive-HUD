#pragma once

namespace StarfieldAdaptiveHUD
{
    struct Config
    {
        static Config Load();

        [[nodiscard]] static std::optional<std::int32_t> ParseVirtualKey(
            std::wstring_view a_value);

        std::filesystem::path iniPath;
        std::int32_t          toggleKey{ static_cast<std::int32_t>(REX::W32::VK_X) };
        bool                  startHidden{ true };
        bool                  showHUDInCombat{ true };
        bool                  hideNotificationsWithHUD{ false };
        bool                  keepInteractionPromptsVisible{ true };
    };
}
