// See LICENSE-mkw-sp

#pragma once

#include "game/ui/ctrl/Button.hh"
#include "game/ui/page/Page.hh"

namespace UI {

// Game-constructed; derive from Page so REPLACE does not emit a MenuPage vtable.
class BattleModeSelectPage : public Page {
public:
    void REPLACED(onInit)();
    REPLACE void onInit() override;
    void REPLACED(onButtonFront)(const PushButton *button);
    REPLACE void onButtonFront(const PushButton *button);

    // MenuPage::m_prevId lives at +0x3ec on the real object.
    PageId &prevId() {
        return *reinterpret_cast<PageId *>(reinterpret_cast<u8 *>(this) + 0x3ec);
    }

private:
    u8 _044[0x6c4 - 0x044];
};
static_assert(sizeof(BattleModeSelectPage) == 0x6c4);

} // namespace UI
