// See LICENSE-mkw-sp

#pragma once

#include "game/ui/ctrl/Button.hh"
#include "game/ui/page/Page.hh"

namespace UI {

// Game-constructed; derive from Page so REPLACE does not emit a MenuPage vtable.
class DriftSelectPage : public Page {
public:
    void REPLACED(onButtonFront)(PushButton *button, u32 localPlayerId);
    REPLACE void onButtonFront(PushButton *button, u32 localPlayerId);

private:
    u8 _044[0x6cc - 0x044];
};
static_assert(sizeof(DriftSelectPage) == 0x6cc);

} // namespace UI
