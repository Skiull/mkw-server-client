#include "TimeTrialCheats.hh"

#include "game/system/RaceManager.hh"
#include "game/system/SaveManager.hh"

#include <cstring>

extern "C" {
#include <revolution.h>
}

extern "C" {
u8 TimeTrialCheats_itemBoxes = 0;
u8 TimeTrialCheats_noLapIncrease = 0;
// Also read by the ghost save patch in TimeAttackSplitsPage.S.
u8 TimeTrialCheats_practiceUsed = 0;
u8 SP_vanillaTimeTrialSession = 0;
}

namespace SP {

static bool &s_practiceUsed = reinterpret_cast<bool &>(TimeTrialCheats_practiceUsed);

bool IsGhostReplay() {
    if (!System::RaceManager::Instance() || !IsOfflineTimeTrial()) {
        return false;
    }
    const auto &scenario = System::RaceConfig::Instance()->raceScenario();
    return scenario.players[0].type == System::RaceConfig::Player::Type::Ghost;
}

void ResetPracticeUsed() {
    if (s_practiceUsed) {
        SP_LOG("TimeTrialCheats: new race, ghost saving allowed again");
    }
    s_practiceUsed = false;
}

void MarkPracticeUsed() {
    if (!s_practiceUsed) {
        SP_LOG("TimeTrialCheats: practice tool used, this run's ghost won't be saved");
    }
    s_practiceUsed = true;
}

bool PracticeUsed() {
    return s_practiceUsed;
}

// The run's own license/ghost save requests come in as the race ends, a moment after the race
// scene is gone at most. After that window, saves are the player's again (menus, options).
static OSTime s_dropSavesUntil = 0;

void EndPracticeRun() {
    if (s_practiceUsed) {
        s_dropSavesUntil = OSGetTime() + OSSecondsToTicks(static_cast<OSTime>(10));
    }
    s_practiceUsed = false;
}

bool DropRunSaves() {
    return s_practiceUsed || (s_dropSavesUntil != 0 && OSGetTime() < s_dropSavesUntil);
}

static u8 s_license[System::SaveManager::LicenseSize];
static u8 *s_licenseSource = nullptr;

void SnapshotLicense() {
    s_licenseSource = nullptr;
    auto *saveManager = System::SaveManager::Instance();
    if (!saveManager || !IsOfflineTimeTrial()) {
        return;
    }
    u8 *license = saveManager->currentLicense();
    if (!license) {
        return;
    }
    memcpy(s_license, license, sizeof(s_license));
    s_licenseSource = license;
}

void RestoreLicenseIfPracticeUsed() {
    if (s_practiceUsed && s_licenseSource) {
        auto *saveManager = System::SaveManager::Instance();
        if (saveManager && saveManager->currentLicense() == s_licenseSource) {
            memcpy(s_licenseSource, s_license, sizeof(s_license));
            SP_LOG("TimeTrialCheats: practice run, license put back as it was before the race");
        }
    }
    s_licenseSource = nullptr;
}

} // namespace SP
