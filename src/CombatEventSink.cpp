#include "CombatEventSink.h"

#include "HudController.h"

namespace StarfieldAdaptiveHUD
{
    namespace
    {
        // Official SFSE 0.2.21 maps TESCombatEvent as a global event-source
        // object at this Starfield 1.16.244 module offset. CommonLibSF's current
        // GetEventSource wrapper has relocation ID 0 and must not be called.
        constexpr std::size_t kTESCombatEventSourceOffset = 0x05977B58;
    }

    CombatEventSink& CombatEventSink::GetSingleton()
    {
        static CombatEventSink singleton;
        return singleton;
    }

    void CombatEventSink::Install()
    {
        auto& sink = GetSingleton();
        if (sink._installed) {
            return;
        }

        REL::Relocation<RE::BSTEventSource<RE::TESCombatEvent>*> eventSource{
            REL::Offset{ kTESCombatEventSourceOffset }
        };
        auto* const source = eventSource.get();
        if (!source) {
            REX::FAIL("TESCombatEvent source is unavailable");
        }

        source->RegisterSink(std::addressof(sink));
        sink._installed = true;
        REX::INFO("Combat event sink registered");
    }

    RE::BSEventNotifyControl CombatEventSink::ProcessEvent(
        const RE::TESCombatEvent& a_event,
        RE::BSTEventSource<RE::TESCombatEvent>*)
    {
        const auto* const player = RE::PlayerCharacter::GetSingleton();
        if (!player || a_event.source.get() != player) {
            return RE::BSEventNotifyControl::kContinue;
        }

        switch (a_event.state) {
        case RE::ACTOR_COMBAT_STATE::kCombat:
        case RE::ACTOR_COMBAT_STATE::kSearching:
            HudController::GetSingleton().OnPlayerCombatStateChanged(true);
            break;
        case RE::ACTOR_COMBAT_STATE::kNone:
            HudController::GetSingleton().OnPlayerCombatStateChanged(false);
            break;
        default:
            break;
        }

        return RE::BSEventNotifyControl::kContinue;
    }
}
