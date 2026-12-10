#pragma once

#include "game/ui/UIControl.hh"

namespace UI {

class AwardDemoCongratulations : public LayoutUIControl {
public:
    AwardDemoCongratulations();
    ~AwardDemoCongratulations() override;
    void initSelf() override;
    void vf_28() override;
    const char *getTypeName() override;

    // Offline battle awards (AwardBT archive): also the draw and team variants.
    void load(bool isWin, bool isDraw, bool isTeams);
};
static_assert(sizeof(AwardDemoCongratulations) == 0x174);

} // namespace UI
