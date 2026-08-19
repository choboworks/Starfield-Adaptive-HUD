#pragma once

namespace StarfieldAdaptiveHUD
{
    class MainThreadMenuPump
    {
    public:
        static void Install();

    private:
        using AdvanceActiveMenus = void* (*)(void*, void*, void*, void*);

        static void* Thunk(void* a_arg1, void* a_arg2, void* a_arg3, void* a_arg4);

        static inline std::atomic<AdvanceActiveMenus> _original{ nullptr };
    };
}
