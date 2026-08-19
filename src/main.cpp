#include "CombatEventSink.h"
#include "Config.h"
#include "HudController.h"
#include "MainThreadMenuPump.h"

namespace
{
    void OnSFSEMessage(SFSE::MessagingInterface::Message* a_message)
    {
        if (a_message &&
            a_message->type == SFSE::MessagingInterface::kPostDataLoad) {
            StarfieldAdaptiveHUD::CombatEventSink::Install();
        }
    }

    void InitializePlugin()
    {
        auto& controller = StarfieldAdaptiveHUD::HudController::GetSingleton();
        controller.Initialize(StarfieldAdaptiveHUD::Config::Load());

        StarfieldAdaptiveHUD::MainThreadMenuPump::Install();

        const auto* const messaging = SFSE::GetMessagingInterface();
        if (!messaging || !messaging->RegisterListener(OnSFSEMessage)) {
            REX::FAIL("Unable to register the SFSE messaging listener");
        }

        REX::INFO("Starfield Adaptive HUD 1.0.0 loaded");
    }
}

SFSE_PLUGIN_PRELOAD(const SFSE::PreLoadInterface* a_sfse)
{
    SFSE::Init(a_sfse, { .trampoline = true, .trampolineSize = 512 });
    return true;
}

SFSE_PLUGIN_LOAD(const SFSE::LoadInterface* a_sfse)
{
    SFSE::Init(a_sfse, { .trampoline = true, .trampolineSize = 512 });
    InitializePlugin();
    return true;
}
