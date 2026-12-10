// See LICENSE-mkw-sp

#include "CtrlRaceRankNum.hh"

#include "game/system/RaceConfig.hh"

#include <sp/TimeTrialCheats.hh>
#include <sp/settings/Settings.hh>

namespace UI {

void CtrlRaceRankNum::calcSelf() {
    setVisible(!isDisabled());

    REPLACED(calcSelf)();
}

bool CtrlRaceRankNum::vf_48() {
    if (isDisabled()) {
        return true;
    }

    return REPLACED(vf_48)();
}

bool CtrlRaceRankNum::isDisabled() const {
    // VS and battles always show it.
    if (!SP::IsOfflineTimeTrial()) {
        return false;
    }

    if (System::RaceConfig::Instance()->raceScenario().playerCount <= 1) {
        return true;
    }

    return Settings::getSetting<Settings::Setting::PositionTracker>() !=
            Settings::PositionTracker::All;
}

} // namespace UI
