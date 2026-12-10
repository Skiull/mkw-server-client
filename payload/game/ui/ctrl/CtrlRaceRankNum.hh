// See LICENSE-mkw-sp

#pragma once

#include "game/ui/ctrl/CtrlRaceBase.hh"

namespace UI {

// The position (1st, 2nd...) in the corner of the HUD.
class CtrlRaceRankNum : public CtrlRaceBase {
public:
    void REPLACED(calcSelf)();
    REPLACE void calcSelf() override;
    bool REPLACED(vf_48)();
    REPLACE bool vf_48() override;

private:
    // In Time Trials (Practice and ghost replays), the Position Tracker setting.
    bool isDisabled() const;

    u8 m_rank;
    u32 m_playerId;
    nw4r::lyt::Pane *_1a0;
};
static_assert(sizeof(CtrlRaceRankNum) == 0x1a4);

} // namespace UI
