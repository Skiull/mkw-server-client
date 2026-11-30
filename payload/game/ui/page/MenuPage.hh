// See LICENSE-mkw-sp

#pragma once

#include "game/ui/MiiGroup.hh"
#include "game/ui/ctrl/Button.hh"
#include "game/ui/ctrl/CtrlMenuPageTitleText.hh"
#include "game/ui/page/Page.hh"

namespace UI {

// Layout-compatible with the game's MenuPage. Methods are Absolute (game-provided).
// Do not subclass this for REPLACE hooks — that emits a vtable. Use Page + padding instead
// (see DriftSelectPage / BattleModeSelectPage / RaceMenuPage).
class MenuPage : public Page {
public:
    static TypeInfo *GetTypeInfo();

    void startReplace(PageId pageId, const PushButton *button);
    void startReplacePreviousPage(f32 delay);
    void onBackButtonFront(const PushButton *button);
    void requestChangeSection(SectionId sectionId, const PushButton *button);
    void pushMessage(u32 messageId, MessageInfo *info = nullptr);
    bool checkAllMulti();

protected:
    MiiGroup *m_miiGroup;
    PushButton **m_buttons;

private:
    u8 _04c[0x2bc - 0x04c];

protected:
    CtrlMenuPageTitleText *m_instructionText;

private:
    u8 _2c0[0x310 - 0x2c0];

protected:
    MessageInfo m_titleMessage;

private:
    u8 _3d4[0x3d8 - 0x3d4];

protected:
    u32 m_buttonCount;

private:
    u8 _3dc[0x3e8 - 0x3dc];

protected:
    PageId m_replacement;

public:
    PageId m_prevId;

private:
    u8 _3f0[0x430 - 0x3f0];
};
static_assert(sizeof(MenuPage) == 0x430);

} // namespace UI
