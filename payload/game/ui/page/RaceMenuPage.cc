// Optimized for size: the payload must stay below the loader at 0x80b00000 (see sp/crtsavres.S).
#pragma GCC optimize("Os")

#include "RaceMenuPage.hh"

#include "game/system/RaceConfig.hh"
#include "game/ui/Section.hh"
#include "game/ui/SectionManager.hh"
#include "game/ui/page/SettingsPage.hh"

#include <sp/SaveStateManager.hh>
#include <sp/SegmentTimer.hh>
#include <sp/TimeTrialCheats.hh>
#include <sp/VanillaTimeTrial.hh>

namespace UI {

namespace {

// An offline VS, Time Trial or battle race: no racer comes from the network. Section.cc adds
// our Settings page to the offline race sections only. Online races keep the game's own pause
// menu: the race carries on underneath it, and leaving it for another page could leave this
// console's menu state out of step with the room.
bool IsOfflineRace() {
    auto *raceConfig = System::RaceConfig::Instance();
    if (raceConfig == nullptr) {
        return false;
    }
    auto &scenario = raceConfig->raceScenario();
    using GameMode = System::RaceConfig::GameMode;
    if (scenario.gameMode != GameMode::OfflineVS && scenario.gameMode != GameMode::TimeAttack &&
            scenario.gameMode != GameMode::OfflineBT) {
        return false;
    }
    for (u32 i = 0; i < 12; i++) {
        if (scenario.players[i].type == System::RaceConfig::Player::Type::Online) {
            return false;
        }
    }
    return true;
}

using B = RaceMenuPage::ButtonId;

const B taButtons[] = {B::Continue1, B::Restart1, B::SaveState, B::LoadState, B::ChangeCourse,
        B::ChangeCharacter, B::Settings, B::Quit1};
const B taButtonsSeg[] = {B::Continue1, B::Restart1, B::SaveState, B::LoadState, B::SetSegmentEnd,
        B::ClearSegmentEnd, B::ChangeCourse, B::ChangeCharacter, B::Settings, B::Quit1};
const B taButtonsNoSS[] = {
        B::Continue1, B::Restart1, B::ChangeCourse, B::ChangeCharacter, B::Settings, B::Quit1};
const B vsButtons[] = {B::Continue1, B::Restart1, B::Settings, B::Quit1};
const B ghostWatchButtons[] = {B::Continue2, B::Restart3, B::BattleGhost, B::ChangeCourse,
        B::ChangeCharacter, B::Settings, B::Quit1};
const B replayButtons[] = {B::ContinueReplay, B::RestartReplay, B::Settings, B::QuitReplay};

bool UseTaButtons() {
    // Vanilla Time Trials session keeps the stock pause menu entirely.
    return IsOfflineRace() && SP::IsOfflineTimeTrial() && !SP::IsVanillaTimeTrialSession();
}

const B *CurrentTaButtons() {
    if (SP::SaveStatesAllowed() && SP::SegmentTimerAllowed()) {
        return taButtonsSeg;
    }
    if (SP::SaveStatesAllowed()) {
        return taButtons;
    }
    return taButtonsNoSS;
}

s32 CurrentTaButtonCount() {
    if (SP::SaveStatesAllowed() && SP::SegmentTimerAllowed()) {
        return std::size(taButtonsSeg);
    }
    if (SP::SaveStatesAllowed()) {
        return std::size(taButtons);
    }
    return std::size(taButtonsNoSS);
}

} // namespace

PageId RaceMenuPage::s_settingsOpenedFrom = PageId::None;

void RaceMenuPage::OnSettingsActivated() {
    if (s_settingsOpenedFrom == PageId::None) {
        return;
    }
    auto *section = SectionManager::Instance()->currentSection();
    if (auto *page = section->page(s_settingsOpenedFrom)) {
        // Clear its replacement, so that it doesn't send us back here.
        static_cast<RaceMenuPage *>(page)->setReplacement(PageId::None);
    }
    s_settingsOpenedFrom = PageId::None;
}

bool RaceMenuPage::hasSPButtons() {
    // Our ids reuse the game's: only handle them when this page shows one of our lists.
    const ButtonId *buttons = getButtons();
    return buttons == taButtons || buttons == taButtonsSeg || buttons == taButtonsNoSS ||
            buttons == vsButtons;
}

bool RaceMenuPage::hasReplayButtons() {
    // Separate from hasSPButtons: these lists show the game's BattleGhost (our SetSegmentEnd id).
    const ButtonId *buttons = getButtons();
    return buttons == ghostWatchButtons || buttons == replayButtons;
}

void RaceMenuPage::onButtonFront(PushButton *button, u32 localPlayerId) {
    if (hasReplayButtons() && static_cast<ButtonId>(button->m_index) == ButtonId::Settings) {
        if (IsOfflineRace()) {
            onSettingsButtonFront(button);
        }
        return;
    }
    if (hasSPButtons()) {
        switch (static_cast<ButtonId>(button->m_index)) {
        case ButtonId::Settings:
            if (IsOfflineRace()) {
                onSettingsButtonFront(button);
            }
            return;
        case ButtonId::SaveState:
            if (SP::SaveStatesAllowed()) {
                if (auto *saveStateManager = SP::SaveStateManager::Instance()) {
                    saveStateManager->save();
                }
            }
            return;
        case ButtonId::LoadState:
            if (SP::SaveStatesAllowed()) {
                if (auto *saveStateManager = SP::SaveStateManager::Instance()) {
                    saveStateManager->reload();
                }
            }
            return;
        case ButtonId::SetSegmentEnd:
            if (SP::SegmentTimerAllowed()) {
                SP::SegmentTimer::SetSegmentEndFromPlayer();
            }
            return;
        case ButtonId::ClearSegmentEnd:
            if (SP::SegmentTimerAllowed()) {
                SP::SegmentTimer::ClearSegmentEnd();
            }
            return;
        default:
            break;
        }
    }
    REPLACED(onButtonFront)(button, localPlayerId);
}

void RaceMenuPage::onSettingsButtonFront(PushButton *button) {
    auto *section = SectionManager::Instance()->currentSection();
    auto *menuSettingsPage = section->page<PageId::MenuSettings>();
    if (menuSettingsPage == nullptr) {
        return; // Not one of the sections that Section.cc adds the page to
    }
    menuSettingsPage->configure(nullptr, id());
    s_settingsOpenedFrom = id();
    setReplacement(PageId::MenuSettings);
    startReplace(Anim::Next, button->getDelay());
}

s32 TaRaceMenuPage::getButtonCount() {
    if (!UseTaButtons()) {
        return REPLACED(getButtonCount)();
    }
    return CurrentTaButtonCount();
}

const RaceMenuPage::ButtonId *TaRaceMenuPage::getButtons() {
    if (!UseTaButtons()) {
        return REPLACED(getButtons)();
    }
    return CurrentTaButtons();
}

const char *TaRaceMenuPage::getResFileName() {
    if (!UseTaButtons()) {
        return REPLACED(getResFileName)();
    }
    if (SP::SaveStatesAllowed() && SP::SegmentTimerAllowed()) {
        return "PauseMenuTimeAttackSPSeg";
    }
    return SP::SaveStatesAllowed() ? "PauseMenuTimeAttackSP" : "PauseMenuTimeAttackSPNoSS";
}

s32 VsRaceMenuPage::getButtonCount() {
    return IsOfflineRace() ? static_cast<s32>(std::size(vsButtons)) : REPLACED(getButtonCount)();
}

const RaceMenuPage::ButtonId *VsRaceMenuPage::getButtons() {
    return IsOfflineRace() ? vsButtons : REPLACED(getButtons)();
}

const char *VsRaceMenuPage::getResFileName() {
    return IsOfflineRace() ? "PauseMenuVSSP" : REPLACED(getResFileName)();
}

s32 BtRaceMenuPage::getButtonCount() {
    return IsOfflineRace() ? static_cast<s32>(std::size(vsButtons)) : REPLACED(getButtonCount)();
}

const RaceMenuPage::ButtonId *BtRaceMenuPage::getButtons() {
    return IsOfflineRace() ? vsButtons : REPLACED(getButtons)();
}

const char *BtRaceMenuPage::getResFileName() {
    return IsOfflineRace() ? "PauseMenuVSSP" : REPLACED(getResFileName)();
}

s32 GhostWatchRaceMenuPage::getButtonCount() {
    return std::size(ghostWatchButtons);
}

const RaceMenuPage::ButtonId *GhostWatchRaceMenuPage::getButtons() {
    return ghostWatchButtons;
}

bool GhostWatchRaceMenuPage::getOptionClosable() {
    return true;
}

const char *GhostWatchRaceMenuPage::getResFileName() {
    return "PauseMenuGhostWatchSP";
}

s32 ReplayGhostRaceMenuPage::getButtonCount() {
    return IsOfflineRace() ? static_cast<s32>(std::size(replayButtons))
                           : REPLACED(getButtonCount)();
}

const RaceMenuPage::ButtonId *ReplayGhostRaceMenuPage::getButtons() {
    return IsOfflineRace() ? replayButtons : REPLACED(getButtons)();
}

const char *ReplayGhostRaceMenuPage::getResFileName() {
    return IsOfflineRace() ? "PauseMenuReplayTASP" : REPLACED(getResFileName)();
}

} // namespace UI
