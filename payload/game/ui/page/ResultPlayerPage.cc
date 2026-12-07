#include "ResultPlayerPage.hh"

#include "game/system/RaceConfig.hh"
#include "game/ui/page/RaceMenuPage.hh"

namespace UI {

// Offline battles: race results, then the free-for-all total or our team total (from mkw-sp).

PageId ResultRaceUpdatePage::getReplacement() {
    auto *raceConfig = System::RaceConfig::Instance();
    if (!raceConfig->isOfflineBattle()) {
        return REPLACED(getReplacement)();
    }
    return raceConfig->raceScenario().spMaxTeamSize < 2 ? PageId::ResultRaceTotal
                                                        : PageId::ResultTeamVSTotal;
}

PageId ResultRaceTotalPage::getReplacement() {
    if (!System::RaceConfig::Instance()->isOfflineBattle()) {
        return REPLACED(getReplacement)();
    }
    return RaceMenuPage::IsLastMatch() ? PageId::AfterBtFinal : PageId::AfterBtMenu;
}

} // namespace UI
