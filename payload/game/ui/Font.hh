#pragma once

#include "game/ui/MessageInfo.hh"

#include "game/system/Mii.hh"
#include <nw4r/lyt/lyt_textBox.hh>

namespace UI {

class GlyphRenderer {
private:
    REPLACE void setupColors(u32 formatId, u32 colorId);

    static GXColor GXColorS10ToGXColor(GXColorS10 color);

    nw4r::lyt::TextBox *m_textBox;
    u32 m_formatId;
    u32 m_colorId;
    u8 _0c[0x10 - 0x0c];
};
static_assert(sizeof(GlyphRenderer) == 0x10);

} // namespace UI
