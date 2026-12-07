#include "SectionParams.hh"

extern "C" const s16 GlobalContext_SizeInBytes;
const s16 GlobalContext_SizeInBytes = sizeof(UI::SectionParams);

namespace UI {

u8 SectionParams::getLocalPlayerCount() const {
    return m_localPlayerCount;
}

} // namespace UI