#pragma once

#include "game/ui/UIControl.hh"

#include <memory>

namespace UI {

// The name tag over a kart in races.
class CtrlRaceNameBalloon : public LayoutUIControl {
public:
    // Shows the player's MKW Lounge rank instead of the star rank, if they chose to.
    REPLACE void refresh(u32 playerId);
    void REPLACED(refresh)(u32 playerId);
    // Applies the Time Trials ghost tag visibility setting.
    void REPLACED(calcSelf)();
    REPLACE void calcSelf() override;

private:
    void refreshGhostText(u32 playerId);

    u8 _174[0x178 - 0x174];
    s32 m_playerId;
    u8 _17c[0x188 - 0x17c];
};
static_assert(sizeof(CtrlRaceNameBalloon) == 0x188);

// From mkw-sp: room for a name tag per racer (the game has 3), so every ghost can have one in
// Time Trials. The arrays that didn't fit are moved (CtrlRaceNameBalloon.S).
class BalloonManager {
public:
    REPLACE BalloonManager();
    ~BalloonManager();
    REPLACE void dt(s32 type);

    REPLACE void init(u8 localPlayerId);
    REPLACE void addNameControl(CtrlRaceNameBalloon *nameControl);

private:
    u8 _00[0x03 - 0x00];
    u8 m_localPlayerId;
    u32 m_nameCount = 0;
    u8 _08[0x14 - 0x08];
    s32 m_playerIds[12];
    bool m_nameIsEnabled[12];                // Moved
    std::unique_ptr<Vec3[]> m_namePositions; // Modified
    u8 _54[0xc4 - 0x54];
};
static_assert(sizeof(BalloonManager) == 0xc4);

} // namespace UI
