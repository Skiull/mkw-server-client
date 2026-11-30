#include "SectionParams.hh"

extern "C" const s16 GlobalContext_SizeInBytes;
const s16 GlobalContext_SizeInBytes = sizeof(UI::SectionParams);

namespace UI {

u8 SectionParams::getLocalPlayerCount() const {
    return m_localPlayerCount;
}

void SectionParams::copyPlayerMiis() {
    // Vanilla GlobalContext::copyPlayerMiis (same layout / this pointer)
    reinterpret_cast<void (*)(SectionParams *)>(0x805e39d8)(this);
}

} // namespace UI