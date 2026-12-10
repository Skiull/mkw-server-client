// See LICENSE-mkw-sp

#pragma once

#include "game/effect/KartEffect.hh"

namespace Effect {

class EffectManager {
public:
    KartEffect *getKartEffect(u32 i) const {
        return m_karts[i];
    }

    static EffectManager *Instance() {
        return s_instance;
    }

private:
    u8 _000[0x068 - 0x000];
    KartEffect **m_karts;
    u8 _06c[0x9f4 - 0x06c];

    static EffectManager *s_instance;
};
static_assert(sizeof(EffectManager) == 0x9f4);

} // namespace Effect
