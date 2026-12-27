// language: C++, file: src/offsets.hpp, target: Android arm64, CounterFlame 1.5.1
#pragma once
#include <cstdint>

namespace cf::off {
    constexpr uintptr_t PC_FPS_CAMERA       = 0x28;
    constexpr uintptr_t PC_MAIN_CAMERA      = 0x30;
    constexpr uintptr_t PC_TRANSFORM        = 0x48;
    constexpr uintptr_t PC_TEAM             = 0x58;
    constexpr uintptr_t PC_MAIN_CAMERA_HOLD = 0x80;
    constexpr uintptr_t PC_MOVEMENT         = 0xa8;
    constexpr uintptr_t PC_PHOTONVIEW       = 0x1b0;
    constexpr uintptr_t PC_TRANSFORM2       = 0x1b8;

    constexpr uintptr_t TR_POSITION         = 0x38;

    constexpr uintptr_t PV_IS_MINE          = 0x60;
    constexpr uintptr_t PV_CONTROLLER       = 0x68;
    constexpr uintptr_t PV_OWNER            = 0x78;
    constexpr uintptr_t PV_OWNER_ACTOR_NR   = 0x80;

    constexpr uintptr_t M_GET_ISDEATH       = 0x2f749b8;
    constexpr uintptr_t M_GET_HEALTH        = 0x2f749e0;
    constexpr uintptr_t M_GET_PHOTON        = 0x2f749c0;
    constexpr uintptr_t M_GET_PLAYER        = 0x2f749c8;
    constexpr uintptr_t M_GET_MAINCAMERA    = 0x2f74850;
    constexpr uintptr_t M_GET_PLAYERLIST    = 0x28b4b3c;
    constexpr uintptr_t M_GET_LOCALPLAYER   = 0x28b49e4;
}
