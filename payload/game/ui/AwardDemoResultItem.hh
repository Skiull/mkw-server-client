#pragma once

#include "game/ui/UIControl.hh"

namespace UI {

class AwardDemoResultItem : public LayoutUIControl {
public:
    AwardDemoResultItem();
    ~AwardDemoResultItem() override;
    void initSelf() override;
    void vf_28() override;
    const char *getTypeName() override;

    void load(u32 positionId, bool isWin, bool r6);
    void refresh(u32 playerId, bool isTeams, bool isMultiPlayer);
    // Offline team battle awards: the player's own rank and team color.
    void refresh(u32 playerId, bool isMultiPlayer, u32 soloRank);
};
static_assert(sizeof(AwardDemoResultItem) == 0x174);

} // namespace UI
