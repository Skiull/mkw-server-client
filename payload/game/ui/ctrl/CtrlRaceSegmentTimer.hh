#pragma once

#include "game/ui/ctrl/CtrlRaceBase.hh"

namespace UI {

class CtrlRaceSegmentTimer : public CtrlRaceBase {
public:
    CtrlRaceSegmentTimer();
    ~CtrlRaceSegmentTimer() override;

    void calcSelf() override;
    void load();
};

} // namespace UI
