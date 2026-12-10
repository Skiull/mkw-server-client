#pragma once

#include "game/system/RaceConfig.hh"

#include <sp/VanillaTimeTrial.hh>
#include <sp/settings/Settings.hh>

namespace SP {

// Time Trial practice tools (save states, item wheel) must never work online. They need an
// offline Time Trial: the TimeAttack game mode, and no racer that comes from the network.
inline bool IsOfflineTimeTrial() {
    auto *raceConfig = System::RaceConfig::Instance();
    if (raceConfig == nullptr) {
        return false;
    }
    auto &scenario = raceConfig->raceScenario();
    if (scenario.gameMode != System::RaceConfig::GameMode::TimeAttack) {
        return false;
    }
    for (u32 i = 0; i < 12; i++) {
        if (scenario.players[i].type == System::RaceConfig::Player::Type::Online) {
            return false;
        }
    }
    return true;
}

// An offline Time Trial that the player drives, not a ghost replay (where player 0 is a ghost).
// The practice tools only make sense, and only work, there.
inline bool IsPlayingOfflineTimeTrial() {
    if (!IsOfflineTimeTrial()) {
        return false;
    }
    const auto &scenario = System::RaceConfig::Instance()->raceScenario();
    return scenario.players[0].type == System::RaceConfig::Player::Type::Local;
}

inline bool InstantRestartAllowed() {
    // Scrapped — soft-reinit / scene reload crashed. Hidden from settings.
    return false;
}

inline bool SegmentTimerAllowed() {
    return IsPlayingOfflineTimeTrial() &&
            Settings::getSetting<Settings::Setting::SegmentTimer>() !=
            Settings::SegmentTimer::Disabled;
}

inline bool ItemWheelAllowed() {
    return IsPlayingOfflineTimeTrial() &&
            Settings::getSetting<Settings::Setting::YButton>() == Settings::YButton::ItemWheel;
}

inline bool SaveStatesAllowed() {
    if (IsVanillaTimeTrialSession()) {
        return false;
    }
    return IsPlayingOfflineTimeTrial() &&
            Settings::getSetting<Settings::Setting::SaveStates>() == Settings::SaveStates::Enabled;
}

inline bool ItemBoxesAllowed() {
    return IsPlayingOfflineTimeTrial() &&
            Settings::getSetting<Settings::Setting::TAItemBoxes>() == Settings::TAItemBoxes::Enabled;
}

inline bool LongerTCsAllowed() {
    return IsPlayingOfflineTimeTrial() &&
            Settings::getSetting<Settings::Setting::TALongerTCs>() == Settings::TALongerTCs::Enabled;
}

inline bool HopDodgePracticeAllowed() {
    return IsPlayingOfflineTimeTrial() &&
            Settings::getSetting<Settings::Setting::TAHopDodgePractice>() ==
            Settings::TAHopDodgePractice::Enabled;
}

inline bool IncomingItemsAllowed() {
    // Scrapped for now — keep hooks inert even if an old settings.ini had it on.
    return false;
}

inline bool NoFallingRoadAllowed() {
    return IsPlayingOfflineTimeTrial() &&
            Settings::getSetting<Settings::Setting::TANoFallingRoad>() ==
            Settings::TANoFallingRoad::Enabled;
}

inline bool NoLapIncreaseAllowed() {
    return IsPlayingOfflineTimeTrial() &&
            Settings::getSetting<Settings::Setting::TANoLapIncrease>() ==
            Settings::TANoLapIncrease::Enabled;
}

// Grid spot and grid size for the player's start, or false for the normal Time Trial start.
inline bool StartingSpotChanged(u32 *spot, u32 *layout) {
    if (!IsPlayingOfflineTimeTrial()) {
        return false;
    }
    u32 s = Settings::getSetting<Settings::Setting::TAStartingSpot>();
    u32 l = Settings::getSetting<Settings::Setting::TAStartingSpotsLayout>();
    if (s <= 1 && l <= 1) {
        return false;
    }
    *spot = s < 1 ? 1 : s;
    *layout = l < *spot ? *spot : l; // The spot has to exist in the grid
    return true;
}

// Like mkw-sp: a run that used a practice tool (item wheel, save states, item boxes, longer
// Thunder Clouds, hop dodge practice) can't save its ghost. Reset when a race scene is created.
void ResetPracticeUsed();
void MarkPracticeUsed();
bool PracticeUsed();
// Called when the race scene ends: the practice flag is cleared, and the run's own saves are
// still dropped for a few seconds (DropRunSaves), but license saves after that go through.
void EndPracticeRun();
bool DropRunSaves();
// Copy of the current license taken when an offline Time Trial starts. If a practice tool was
// used, it's copied back when the race ends, so the run's best time doesn't stay in the license.
void SnapshotLicense();
void RestoreLicenseIfPracticeUsed();

} // namespace SP

extern "C" {
// Read by the item box patches (game/item/ItemBoxes.S), set when a race scene is created.
extern u8 TimeTrialCheats_itemBoxes;
// Read by game/system/LapCount.S, set when a race scene is created.
extern u8 TimeTrialCheats_noLapIncrease;
}
