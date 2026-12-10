// See LICENSE-mkw-sp

#pragma once

#include "game/kart/KartObjectProxy.hh"

namespace Race {

struct DriverSound {
    u8 _000[0x6fa - 0x000];
    bool isLocal;
    u8 _6fb[0x6fc - 0x6fb];
    bool isGhost;
    u8 _6fd[0x708 - 0x6fd];
};
static_assert(sizeof(DriverSound) == 0x708);

class Driver : public Kart::KartObjectProxy {
public:
    DriverSound *sound;

private:
    u8 _010[0x6e4 - 0x010];
};
static_assert(sizeof(Driver) == 0x6e4);

} // namespace Race
