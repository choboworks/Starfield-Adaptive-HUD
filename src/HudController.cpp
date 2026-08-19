#include "HudController.h"

namespace StarfieldAdaptiveHUD
{
    namespace
    {
        constexpr auto kManagedMenuLabels = std::to_array<std::string_view>({
            "HUDMenu",
            "HUDMessagesMenu",
            "SpaceshipHudMenu"
        });

        [[nodiscard]] const std::array<RE::BSFixedString, 3>& GetManagedMenuNames()
        {
            // Function-local initialization is intentional. BSFixedString must not be
            // constructed during DLL static initialization, before SFSE::Init runs.
            static const std::array names{
                RE::BSFixedString{ "HUDMenu" },
                RE::BSFixedString{ "HUDMessagesMenu" },
                RE::BSFixedString{ "SpaceshipHudMenu" }
            };
            return names;
        }

        [[nodiscard]] const RE::BSFixedString& GetConsoleMenuName()
        {
            static const RE::BSFixedString name{ "Console" };
            return name;
        }

        [[nodiscard]] const RE::BSFixedString& GetTextInputMenuName()
        {
            static const RE::BSFixedString name{ "TextInputMenu" };
            return name;
        }

        [[nodiscard]] double GetObjectAlpha(
            const RE::Scaleform::GFx::Value& a_object,
            double a_fallback)
        {
            RE::Scaleform::GFx::Value alpha;
            if (!a_object.GetMember("alpha", &alpha)) {
                return a_fallback;
            }

            if (alpha.IsNumber()) {
                return alpha.GetNumber();
            }
            if (alpha.IsInt()) {
                return static_cast<double>(alpha.GetInt());
            }
            if (alpha.IsUInt()) {
                return static_cast<double>(alpha.GetUInt());
            }
            return a_fallback;
        }

        [[nodiscard]] std::optional<std::uint32_t> GetChildCount(
            const RE::Scaleform::GFx::Value& a_object)
        {
            RE::Scaleform::GFx::Value count;
            if (!a_object.GetMember("numChildren", &count)) {
                return std::nullopt;
            }

            if (count.IsUInt()) {
                return count.GetUInt();
            }
            if (count.IsInt() && count.GetInt() >= 0) {
                return static_cast<std::uint32_t>(count.GetInt());
            }
            if (count.IsNumber() &&
                std::isfinite(count.GetNumber()) &&
                count.GetNumber() >= 0.0) {
                return static_cast<std::uint32_t>(count.GetNumber());
            }
            return std::nullopt;
        }

        [[nodiscard]] bool GetChildAt(
            RE::Scaleform::GFx::Value& a_parent,
            std::uint32_t a_index,
            RE::Scaleform::GFx::Value& a_child)
        {
            const RE::Scaleform::GFx::Value index{ static_cast<std::int32_t>(a_index) };
            return a_parent.Invoke("getChildAt", &a_child, &index, 1) &&
                   a_child.IsDisplayObject();
        }

        [[nodiscard]] bool HasObjectName(
            const RE::Scaleform::GFx::Value& a_object,
            std::string_view a_expectedName)
        {
            RE::Scaleform::GFx::Value name;
            if (!a_object.GetMember("name", &name) || !name.IsString()) {
                return false;
            }

            const auto* const value = name.GetString();
            return value && a_expectedName == value;
        }
    }

    HudController& HudController::GetSingleton()
    {
        static HudController singleton;
        return singleton;
    }

    void HudController::Initialize(Config a_config)
    {
        _config = std::move(a_config);
        _manualVisible = !_config.startHidden;
        _initialized = true;

        REX::INFO(
            "Controller initialized; initial HUD state is {}",
            _manualVisible ? "visible" : "hidden");
    }

    void HudController::OnPlayerCombatStateChanged(bool a_inCombat) noexcept
    {
        // Combat events may originate outside the UI thread. Only publish the
        // logical state here; all controller and Scaleform work stays in Update.
        _pendingCombatState.store(a_inCombat, std::memory_order_relaxed);
        _combatStateDirty.store(true, std::memory_order_release);
    }

    void HudController::Update()
    {
        if (_updateInProgress.test_and_set(std::memory_order_acquire)) {
            return;
        }
        struct UpdateGuard
        {
            ~UpdateGuard()
            {
                flag.clear(std::memory_order_release);
            }

            std::atomic_flag& flag;
        } updateGuard{ _updateInProgress };

        if (!_initialized) {
            return;
        }

        auto* const ui = RE::UI::GetSingleton();
        if (!ui) {
            UpdateHotkeyState(false, nullptr);
            MarkHudUnavailable();
            return;
        }

        const auto hudMenus = GetHudMenus(*ui);
        const bool gameplayHUDLoaded = static_cast<bool>(hudMenus[0]) ||
                                       static_cast<bool>(hudMenus[2]);
        UpdateHotkeyState(gameplayHUDLoaded, ui);

        if (!gameplayHUDLoaded) {
            MarkHudUnavailable();
            return;
        }

        UpdateCombatState();
        ApplyHudState(hudMenus);
    }

    bool HudController::IsEffectivelyVisible() const
    {
        return _manualVisible || _combatForcedVisible;
    }

    bool HudController::IsTextEntryOpen(RE::UI& a_ui) const
    {
        return a_ui.IsMenuOpen(GetConsoleMenuName()) ||
               a_ui.IsMenuOpen(GetTextInputMenuName());
    }

    bool HudController::ReadHotkeyDown() const
    {
        constexpr std::uint16_t kDownMask = 0x8000;
        const auto state = static_cast<std::uint16_t>(REX::W32::GetKeyState(_config.toggleKey));
        return (state & kDownMask) != 0;
    }

    void HudController::UpdateHotkeyState(bool a_hotkeyAllowed, RE::UI* a_ui)
    {
        const bool isDown = ReadHotkeyDown();
        const bool wasPressed = _hotkeyStateInitialized && isDown && !_lastHotkeyDown;

        _hotkeyStateInitialized = true;
        _lastHotkeyDown = isDown;

        if (wasPressed && a_hotkeyAllowed && a_ui && !IsTextEntryOpen(*a_ui)) {
            ToggleHud();
        }
    }

    void HudController::ToggleHud()
    {
        _manualVisible = !IsEffectivelyVisible();
        _combatForcedVisible = false;
        std::ranges::fill(_lastAppliedVisibilities, std::nullopt);

        REX::INFO("Hotkey toggled HUD {}", _manualVisible ? "on" : "off");
    }

    void HudController::UpdateCombatState()
    {
        if (!_config.showHUDInCombat ||
            !_combatStateDirty.exchange(false, std::memory_order_acquire)) {
            return;
        }

        const bool inCombat = _pendingCombatState.load(std::memory_order_relaxed);
        if (_lastCombatState && inCombat == *_lastCombatState) {
            return;
        }

        if (inCombat) {
            if (!IsEffectivelyVisible()) {
                _combatForcedVisible = true;
                std::ranges::fill(_lastAppliedVisibilities, std::nullopt);
                REX::INFO("Combat started; HUD shown temporarily");
            }
        } else if (_combatForcedVisible) {
            _combatForcedVisible = false;
            std::ranges::fill(_lastAppliedVisibilities, std::nullopt);
            REX::INFO("Combat ended; HUD restored to the manual state");
        }

        _lastCombatState = inCombat;
    }

    HudController::HudMenus HudController::GetHudMenus(RE::UI& a_ui)
    {
        HudMenus result;
        const auto& names = GetManagedMenuNames();
        for (std::size_t index = 0; index < result.size(); ++index) {
            result[index] = a_ui.GetMenu(names[index]);
        }
        return result;
    }

    void HudController::ApplyHudState(const HudMenus& a_hudMenus)
    {
        constexpr std::size_t kGroundHudMenuIndex = 0;
        constexpr std::size_t kNotificationsMenuIndex = 1;
        const bool hudVisible = IsEffectivelyVisible();
        bool appliedAny = false;

        for (std::size_t index = 0; index < a_hudMenus.size(); ++index) {
            const auto& menu = a_hudMenus[index];
            if (!menu) {
                _lastHudMenus[index] = nullptr;
                _lastAppliedVisibilities[index].reset();
                _framesUntilRefresh[index] = 0;
                _applyFailureLogged[index] = false;
                continue;
            }

            if (index == kNotificationsMenuIndex && !_config.hideNotificationsWithHUD) {
                // Leave the game's notification layer entirely alone. This preserves
                // its own contextual visibility and all queued notification states.
                _lastHudMenus[index] = menu.get();
                _lastAppliedVisibilities[index].reset();
                _framesUntilRefresh[index] = 0;
                continue;
            }

            const bool targetVisible = hudVisible;
            const bool menuChanged = _lastHudMenus[index] != menu.get();
            const bool stateChanged = !_lastAppliedVisibilities[index] ||
                                      *_lastAppliedVisibilities[index] != targetVisible;
            // While hidden, periodically reassert alpha in case the game rebuilt
            // the root display object. While visible, restore alpha once and then
            // leave all contextual fading to the game.
            const bool selectiveGroundHudHidden =
                index == kGroundHudMenuIndex &&
                _config.keepInteractionPromptsVisible &&
                !targetVisible;
            const bool refreshDue = !targetVisible &&
                                    (selectiveGroundHudHidden ||
                                     _framesUntilRefresh[index] == 0);

            if (!menuChanged && !stateChanged && !refreshDue) {
                if (!targetVisible && _framesUntilRefresh[index] > 0) {
                    --_framesUntilRefresh[index];
                }
                continue;
            }

            const bool stateApplied =
                index == kGroundHudMenuIndex && _config.keepInteractionPromptsVisible ?
                    SetGroundHudVisible(*menu, targetVisible) :
                    SetHudRootVisible(*menu, targetVisible);
            if (!stateApplied) {
                if (!_applyFailureLogged[index]) {
                    REX::WARN(
                        "Unable to apply the HUD state to {}; the mod will retry",
                        kManagedMenuLabels[index]);
                    _applyFailureLogged[index] = true;
                }
                _lastAppliedVisibilities[index].reset();
                _framesUntilRefresh[index] = 0;
                continue;
            }

            _applyFailureLogged[index] = false;
            _lastHudMenus[index] = menu.get();
            _lastAppliedVisibilities[index] = targetVisible;
            _framesUntilRefresh[index] = targetVisible ? 0 : kVisibilityRefreshFrames;
            appliedAny = true;
        }

        if (appliedAny &&
            (!_lastReportedVisibility || *_lastReportedVisibility != hudVisible)) {
            REX::INFO(
                "HUD is now {}; notifications {}; interaction prompts {}",
                hudVisible ? "visible" : "hidden",
                _config.hideNotificationsWithHUD ? "follow the HUD" : "are left unchanged",
                _config.keepInteractionPromptsVisible ? "are preserved" : "follow the HUD");
            _lastReportedVisibility = hudVisible;
        }
    }

    void HudController::MarkHudUnavailable()
    {
        std::ranges::fill(_lastHudMenus, nullptr);
        std::ranges::fill(_lastAppliedVisibilities, std::nullopt);
        std::ranges::fill(_framesUntilRefresh, 0);
        std::ranges::fill(_applyFailureLogged, false);
        _lastReportedVisibility.reset();
    }

    bool HudController::GetHudRootObject(
        RE::IMenu& a_hudMenu,
        RE::Scaleform::GFx::Value& a_rootObject)
    {
        const auto movie = a_hudMenu.uiMovie;
        if (!movie || !movie->asMovieRoot) {
            return false;
        }

        const auto* const rootPath = a_hudMenu.GetRootPath();
        if (rootPath && *rootPath &&
            movie->asMovieRoot->GetVariable(&a_rootObject, rootPath) &&
            a_rootObject.IsObject()) {
            return true;
        }

        if (a_hudMenu.menuObj.IsObject()) {
            a_rootObject = a_hudMenu.menuObj;
            return true;
        }

        return false;
    }

    bool HudController::SetGroundHudVisible(RE::IMenu& a_hudMenu, bool a_visible)
    {
        RE::Scaleform::GFx::Value rootObject;
        if (!GetHudRootObject(a_hudMenu, rootObject)) {
            return false;
        }

        constexpr std::uint32_t kMaximumRootChildren = 256;
        const auto childCount = GetChildCount(rootObject);
        if (!childCount || *childCount > kMaximumRootChildren) {
            return false;
        }

        // Verify that the prompt is a direct child before touching anything. If a
        // future game/interface update changes the layout, fail open instead of
        // accidentally hiding interactions together with the HUD.
        bool foundRolloverWidget = false;
        for (std::uint32_t index = 0; index < *childCount; ++index) {
            RE::Scaleform::GFx::Value child;
            if (GetChildAt(rootObject, index, child) &&
                HasObjectName(child, "RolloverWidget_mc")) {
                foundRolloverWidget = true;
                break;
            }
        }
        if (!foundRolloverWidget) {
            return false;
        }

        double hudOpacity = 1.0;
        RE::Scaleform::GFx::Value rolloverWidget;
        if (rootObject.GetMember("RolloverWidget_mc", &rolloverWidget) &&
            rolloverWidget.IsDisplayObject()) {
            // Vanilla applies the same configured HUD opacity to every top-level
            // child. This child stays game-controlled while hidden, so it is a
            // reliable value to restore without forcing the user's opacity to 1.
            hudOpacity = GetObjectAlpha(rolloverWidget, hudOpacity);
        }

        // A child cannot override a transparent parent, so the HUDMenu root must
        // remain visible. Only its direct children other than the rollover prompt
        // follow this mod's hidden state.
        const RE::Scaleform::GFx::Value visibleAlpha{ 1.0 };
        if (!rootObject.SetMember("alpha", visibleAlpha)) {
            return false;
        }

        const RE::Scaleform::GFx::Value targetAlpha{ a_visible ? hudOpacity : 0.0 };
        bool appliedAnyWidget = false;
        for (std::uint32_t index = 0; index < *childCount; ++index) {
            RE::Scaleform::GFx::Value child;
            if (!GetChildAt(rootObject, index, child) ||
                HasObjectName(child, "RolloverWidget_mc")) {
                continue;
            }
            appliedAnyWidget = child.SetMember("alpha", targetAlpha) || appliedAnyWidget;
        }
        return appliedAnyWidget;
    }

    bool HudController::SetHudRootVisible(RE::IMenu& a_hudMenu, bool a_visible)
    {
        RE::Scaleform::GFx::Value rootObject;
        if (!GetHudRootObject(a_hudMenu, rootObject)) {
            return false;
        }

        const RE::Scaleform::GFx::Value alphaValue{ a_visible ? 1.0 : 0.0 };
        return rootObject.SetMember("alpha", alphaValue);
    }
}
