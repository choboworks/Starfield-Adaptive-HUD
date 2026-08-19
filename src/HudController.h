#pragma once

#include "Config.h"

namespace StarfieldAdaptiveHUD
{
    class HudController
    {
    public:
        [[nodiscard]] static HudController& GetSingleton();

        void Initialize(Config a_config);
        void OnPlayerCombatStateChanged(bool a_inCombat) noexcept;
        void Update();

    private:
        static constexpr std::size_t   kManagedMenuCount = 3;
        static constexpr std::uint32_t kVisibilityRefreshFrames = 30;

        using HudMenus =
            std::array<RE::Scaleform::Ptr<RE::IMenu>, kManagedMenuCount>;

        [[nodiscard]] bool IsEffectivelyVisible() const;
        [[nodiscard]] bool IsTextEntryOpen(RE::UI& a_ui) const;
        [[nodiscard]] bool ReadHotkeyDown() const;

        [[nodiscard]] static HudMenus GetHudMenus(RE::UI& a_ui);

        void ApplyHudState(const HudMenus& a_hudMenus);
        void MarkHudUnavailable();
        void ToggleHud();
        void UpdateCombatState();
        void UpdateHotkeyState(bool a_hotkeyAllowed, RE::UI* a_ui);

        [[nodiscard]] static bool GetHudRootObject(
            RE::IMenu& a_hudMenu,
            RE::Scaleform::GFx::Value& a_rootObject);
        [[nodiscard]] static bool SetGroundHudVisible(
            RE::IMenu& a_hudMenu,
            bool a_visible);
        [[nodiscard]] static bool SetHudRootVisible(RE::IMenu& a_hudMenu, bool a_visible);

        Config                                      _config;
        std::array<RE::IMenu*, kManagedMenuCount>   _lastHudMenus{};
        std::array<std::optional<bool>, kManagedMenuCount>
                                                    _lastAppliedVisibilities{};
        std::array<std::uint32_t, kManagedMenuCount> _framesUntilRefresh{};
        std::array<bool, kManagedMenuCount>          _applyFailureLogged{};
        std::optional<bool>                         _lastReportedVisibility;
        std::optional<bool>                         _lastCombatState;
        bool                                        _initialized{ false };
        bool                                        _manualVisible{ false };
        bool                                        _combatForcedVisible{ false };
        bool                                        _hotkeyStateInitialized{ false };
        bool                                        _lastHotkeyDown{ false };
        std::atomic_bool                            _pendingCombatState{ false };
        std::atomic_bool                            _combatStateDirty{ false };
        std::atomic_flag                            _updateInProgress = ATOMIC_FLAG_INIT;
    };
}
