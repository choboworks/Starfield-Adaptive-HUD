#include "Config.h"

namespace StarfieldAdaptiveHUD
{
    namespace
    {
        using KeyName = std::pair<std::wstring_view, std::int32_t>;

        constexpr auto kNamedKeys = std::to_array<KeyName>({
            { L"BACKSPACE", REX::W32::VK_BACK },
            { L"TAB", REX::W32::VK_TAB },
            { L"ENTER", REX::W32::VK_RETURN },
            { L"RETURN", REX::W32::VK_RETURN },
            { L"SHIFT", REX::W32::VK_SHIFT },
            { L"CTRL", REX::W32::VK_CONTROL },
            { L"CONTROL", REX::W32::VK_CONTROL },
            { L"ALT", REX::W32::VK_MENU },
            { L"PAUSE", REX::W32::VK_PAUSE },
            { L"CAPSLOCK", REX::W32::VK_CAPITAL },
            { L"ESC", REX::W32::VK_ESCAPE },
            { L"ESCAPE", REX::W32::VK_ESCAPE },
            { L"SPACE", REX::W32::VK_SPACE },
            { L"SPACEBAR", REX::W32::VK_SPACE },
            { L"PAGEUP", REX::W32::VK_PRIOR },
            { L"PGUP", REX::W32::VK_PRIOR },
            { L"PAGEDOWN", REX::W32::VK_NEXT },
            { L"PGDN", REX::W32::VK_NEXT },
            { L"END", REX::W32::VK_END },
            { L"HOME", REX::W32::VK_HOME },
            { L"LEFT", REX::W32::VK_LEFT },
            { L"UP", REX::W32::VK_UP },
            { L"RIGHT", REX::W32::VK_RIGHT },
            { L"DOWN", REX::W32::VK_DOWN },
            { L"PRINTSCREEN", REX::W32::VK_SNAPSHOT },
            { L"INSERT", REX::W32::VK_INSERT },
            { L"INS", REX::W32::VK_INSERT },
            { L"DELETE", REX::W32::VK_DELETE },
            { L"DEL", REX::W32::VK_DELETE },
            { L"NUMLOCK", REX::W32::VK_NUMLOCK },
            { L"SCROLLLOCK", REX::W32::VK_SCROLL },
            { L"MULTIPLY", REX::W32::VK_MULTIPLY },
            { L"ADD", REX::W32::VK_ADD },
            { L"SUBTRACT", REX::W32::VK_SUBTRACT },
            { L"DECIMAL", REX::W32::VK_DECIMAL },
            { L"DIVIDE", REX::W32::VK_DIVIDE },
            { L"PLUS", REX::W32::VK_OEM_PLUS },
            { L"COMMA", REX::W32::VK_OEM_COMMA },
            { L"MINUS", REX::W32::VK_OEM_MINUS },
            { L"PERIOD", REX::W32::VK_OEM_PERIOD },
        });

        [[nodiscard]] std::wstring Normalize(std::wstring_view a_value)
        {
            const auto first = std::ranges::find_if_not(a_value, [](wchar_t a_ch) {
                return std::iswspace(a_ch) != 0;
            });
            const auto last = std::ranges::find_if_not(a_value | std::views::reverse, [](wchar_t a_ch) {
                return std::iswspace(a_ch) != 0;
            }).base();

            if (first >= last) {
                return {};
            }

            std::wstring result(first, last);
            std::ranges::transform(result, result.begin(), [](wchar_t a_ch) {
                return static_cast<wchar_t>(std::towupper(a_ch));
            });
            return result;
        }

        [[nodiscard]] std::optional<std::uint32_t> ParseUnsigned(
            std::wstring_view a_value,
            std::uint32_t     a_base)
        {
            if (a_value.empty()) {
                return std::nullopt;
            }

            std::uint32_t result = 0;
            for (const auto ch : a_value) {
                std::uint32_t digit = 0;
                if (ch >= L'0' && ch <= L'9') {
                    digit = static_cast<std::uint32_t>(ch - L'0');
                } else if (ch >= L'A' && ch <= L'F') {
                    digit = 10u + static_cast<std::uint32_t>(ch - L'A');
                } else {
                    return std::nullopt;
                }

                if (digit >= a_base || result > (0xFFu - digit) / a_base) {
                    return std::nullopt;
                }
                result = result * a_base + digit;
            }

            return result;
        }

        [[nodiscard]] std::filesystem::path GetIniPath()
        {
            std::array<wchar_t, REX::W32::MAX_PATH> modulePath{};
            const auto length = REX::W32::GetModuleFileNameW(
                REX::W32::GetCurrentModule(),
                modulePath.data(),
                static_cast<std::uint32_t>(modulePath.size()));

            if (length == 0 || length >= modulePath.size()) {
                return std::filesystem::path{ L"Data/SFSE/Plugins/StarfieldAdaptiveHUD.ini" };
            }

            auto result = std::filesystem::path{ modulePath.data() };
            result.replace_extension(L".ini");
            return result;
        }
    }

    Config Config::Load()
    {
        Config result;
        result.iniPath = GetIniPath();

        std::error_code error;
        if (!std::filesystem::exists(result.iniPath, error)) {
            REX::WARN(
                "Configuration file not found at '{}'; using defaults",
                result.iniPath.string());
            return result;
        }

        std::array<wchar_t, 64> keyBuffer{};
        REX::W32::GetPrivateProfileStringW(
            L"Controls",
            L"ToggleKey",
            L"X",
            keyBuffer.data(),
            static_cast<std::uint32_t>(keyBuffer.size()),
            result.iniPath.c_str());

        if (const auto parsedKey = ParseVirtualKey(keyBuffer.data())) {
            result.toggleKey = *parsedKey;
        } else {
            REX::WARN("Invalid Controls.ToggleKey; falling back to X");
        }

        result.startHidden = REX::W32::GetPrivateProfileIntW(
                                 L"Behavior",
                                 L"StartHidden",
                                 1,
                                 result.iniPath.c_str()) != 0;
        result.showHUDInCombat = REX::W32::GetPrivateProfileIntW(
                                     L"Behavior",
                                     L"ShowHUDInCombat",
                                     1,
                                     result.iniPath.c_str()) != 0;
        result.hideNotificationsWithHUD = REX::W32::GetPrivateProfileIntW(
                                              L"Behavior",
                                              L"HideNotificationsWithHUD",
                                              0,
                                              result.iniPath.c_str()) != 0;
        result.keepInteractionPromptsVisible = REX::W32::GetPrivateProfileIntW(
                                                   L"Behavior",
                                                   L"KeepInteractionPromptsVisible",
                                                   1,
                                                   result.iniPath.c_str()) != 0;

        REX::INFO(
            "Configuration loaded: ToggleKey=0x{:02X}, StartHidden={}, ShowHUDInCombat={}, HideNotificationsWithHUD={}, KeepInteractionPromptsVisible={}",
            result.toggleKey,
            result.startHidden,
            result.showHUDInCombat,
            result.hideNotificationsWithHUD,
            result.keepInteractionPromptsVisible);
        return result;
    }

    std::optional<std::int32_t> Config::ParseVirtualKey(std::wstring_view a_value)
    {
        auto normalized = Normalize(a_value);
        if (normalized.starts_with(L"VK_")) {
            normalized.erase(0, 3);
        }

        if (normalized.size() == 1) {
            const auto ch = normalized.front();
            if ((ch >= L'A' && ch <= L'Z') || (ch >= L'0' && ch <= L'9')) {
                return static_cast<std::int32_t>(ch);
            }
        }

        if (normalized.starts_with(L"0X")) {
            if (const auto value = ParseUnsigned(std::wstring_view(normalized).substr(2), 16)) {
                return static_cast<std::int32_t>(*value);
            }
            return std::nullopt;
        }

        if (const auto value = ParseUnsigned(normalized, 10)) {
            return static_cast<std::int32_t>(*value);
        }

        if (normalized.starts_with(L"F")) {
            if (const auto number = ParseUnsigned(std::wstring_view(normalized).substr(1), 10);
                number && *number >= 1 && *number <= 24) {
                return static_cast<std::int32_t>(REX::W32::VK_F1 + *number - 1);
            }
        }

        if (normalized.starts_with(L"NUMPAD")) {
            if (const auto number = ParseUnsigned(std::wstring_view(normalized).substr(6), 10);
                number && *number <= 9) {
                return static_cast<std::int32_t>(REX::W32::VK_NUMPAD0 + *number);
            }
        }

        const auto named = std::ranges::find(kNamedKeys, normalized, &KeyName::first);
        if (named != kNamedKeys.end()) {
            return named->second;
        }

        return std::nullopt;
    }
}
