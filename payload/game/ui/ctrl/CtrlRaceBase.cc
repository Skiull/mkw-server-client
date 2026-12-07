// See LICENSE-mkw-sp

#include "CtrlRaceBase.hh"

#include "game/system/RaceConfig.hh"
#include "game/ui/SectionManager.hh"
#include "game/ui/page/RacePage.hh"

#include <sp/settings/Settings.hh>

namespace UI {

CtrlRaceBase::CtrlRaceBase() = default;

CtrlRaceBase::~CtrlRaceBase() = default;

s8 CtrlRaceBase::getPlayerId() const {
    auto *section = SectionManager::Instance()->currentSection();
    if (section->id() == SectionId::GhostReplay) {
        auto *racePage = getPage()->downcast<RacePage>();
        if (racePage == nullptr) {
            return -1;
        } else {
            return racePage->watchedPlayerId();
        }
    }

    return REPLACED(getPlayerId)();
}

// HUD Labels setting.
void CtrlRaceBase::calcLabelVisibility(const char *paneName) {
    bool visible = System::RaceConfig::Instance()->raceScenario().localPlayerCount <= 2;
    auto setting = Settings::getSetting<Settings::Setting::HUDLabels>();
    if (setting == Settings::HUDLabels::Hide) {
        visible = false;
    }
    if (auto *pane = m_mainLayout.findPaneByName(paneName)) {
        pane->m_visible = visible;
    }
}

} // namespace UI
