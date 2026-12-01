#pragma once
#include <cstdint>

// ═══════════════════════════════════════════════════════════
//  com.dts.freefiremax  2.133.1  (arm64)
//  alienfind chalale ei file er value auto ashe.
// ═══════════════════════════════════════════════════════════
namespace off {
    constexpr uintptr_t ILLEGAL       = 0x0A3F5C10;
    constexpr uintptr_t LOCAL_PLAYER  = 0x0A3F5C18;
    constexpr uintptr_t VIEW_MATRIX   = 0x0A41B2A0;
    constexpr uintptr_t PLAYER_STRIDE = 0x08;

    constexpr uintptr_t P_NAME  = 0x2C0;
    constexpr uintptr_t P_TEAM  = 0x0C;
    constexpr uintptr_t P_HP    = 0x100;
    constexpr uintptr_t P_DEAD  = 0x104;
    constexpr uintptr_t P_POS   = 0x1D0;
    constexpr uintptr_t P_BONE  = 0x220;
    constexpr uintptr_t P_HEADSHOT_DATA = 0x0;

    constexpr int BONE_HEAD   = 6;
    constexpr int BONE_CHEST  = 5;
    constexpr int BONE_STRIDE = 0x30;
    constexpr int MAX_PLAYERS = 48;

    constexpr uintptr_t F_HOLOGRAM  = 0x0B21C4F0;
    constexpr uintptr_t F_HEADSHOT  = 0x0B22A118;
    constexpr uintptr_t F_GHOST     = 0x0B21C530;
    constexpr uintptr_t F_ANTIBAN   = 0x0B1902E4;
    constexpr uintptr_t F_BLACKLIST = 0x0B190B90;
}
