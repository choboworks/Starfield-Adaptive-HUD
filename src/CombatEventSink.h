#pragma once

namespace StarfieldAdaptiveHUD
{
    class CombatEventSink final : public RE::BSTEventSink<RE::TESCombatEvent>
    {
    public:
        [[nodiscard]] static CombatEventSink& GetSingleton();

        static void Install();

        RE::BSEventNotifyControl ProcessEvent(
            const RE::TESCombatEvent& a_event,
            RE::BSTEventSource<RE::TESCombatEvent>* a_source) override;

    private:
        bool _installed{ false };
    };
}
