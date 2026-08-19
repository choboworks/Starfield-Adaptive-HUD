#include "MainThreadMenuPump.h"

#include "HudController.h"

#include <cstring>

namespace StarfieldAdaptiveHUD
{
    namespace
    {
        // Starfield 1.16.244 Address Library IDs. The engine has two alternate
        // direct calls to UI_AdvanceActiveMenus in its main UI loop.
        constexpr std::uint64_t kUIUpdateCallerID = 99438;
        constexpr std::uint64_t kAdvanceActiveMenusID = 130455;
        constexpr std::array<std::size_t, 2> kCallSiteOffsets{ 0x228, 0x2A1 };

        bool IsExpectedDirectCall(
            const std::uintptr_t a_callSite,
            const std::uintptr_t a_expectedTarget)
        {
            std::uint8_t opcode = 0;
            std::int32_t displacement = 0;
            std::memcpy(std::addressof(opcode),
                reinterpret_cast<const void*>(a_callSite), sizeof(opcode));
            std::memcpy(std::addressof(displacement),
                reinterpret_cast<const void*>(a_callSite + 1), sizeof(displacement));

            if (opcode != 0xE8) {
                return false;
            }

            const auto actualTarget =
                a_callSite + 5 + static_cast<std::intptr_t>(displacement);
            return actualTarget == a_expectedTarget;
        }
    }

    void MainThreadMenuPump::Install()
    {
        if (_original.load(std::memory_order_acquire)) {
            return;
        }

        REL::Relocation<std::uintptr_t> caller{ REL::ID(kUIUpdateCallerID) };
        REL::Relocation<std::uintptr_t> advanceActiveMenus{
            REL::ID(kAdvanceActiveMenusID)
        };

        // Validate every call before changing either one. This keeps the plugin
        // fail-closed if a future runtime changes the surrounding engine code.
        for (const auto offset : kCallSiteOffsets) {
            const auto callSite = caller.address() + offset;
            if (!IsExpectedDirectCall(callSite, advanceActiveMenus.address())) {
                REX::FAIL(
                    "Unexpected UI_AdvanceActiveMenus call site; refusing to patch");
            }
        }

        auto& trampoline = REL::GetTrampoline();
        if (trampoline.empty() ||
            trampoline.free_size() <
                kCallSiteOffsets.size() * sizeof(REL::ASM::JMP14)) {
            REX::FAIL("SFSE trampoline is unavailable or too small for the UI pump");
        }

        _original.store(
            reinterpret_cast<AdvanceActiveMenus>(advanceActiveMenus.address()),
            std::memory_order_release);

        for (const auto offset : kCallSiteOffsets) {
            trampoline.write_call<5>(caller.address() + offset, Thunk);
        }

        REX::INFO("Main/UI-thread menu pump installed");
    }

    void* MainThreadMenuPump::Thunk(
        void* a_arg1,
        void* a_arg2,
        void* a_arg3,
        void* a_arg4)
    {
        const auto original = _original.load(std::memory_order_acquire);
        auto* const result = original ?
                                 original(a_arg1, a_arg2, a_arg3, a_arg4) :
                                 nullptr;

        static std::atomic_flag firstTickLogged = ATOMIC_FLAG_INIT;
        if (!firstTickLogged.test_and_set(std::memory_order_relaxed)) {
            REX::INFO("First main/UI-thread HUD update tick received");
        }

        // Scaleform is mutated only after Starfield has finished advancing its
        // active menus on the main/UI thread.
        HudController::GetSingleton().Update();
        return result;
    }
}
