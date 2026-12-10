// See LICENSE-mkw-sp

#include "BattleModeSelectPage.hh"

#include "game/system/RaceConfig.hh"
#include "game/ui/SectionManager.hh"
#include "game/ui/page/MenuPage.hh"
#include "game/ui/page/SettingsPage.hh"

#include <sp/settings/Settings.hh>

extern "C" {
#include <revolution.h>
}

namespace UI {

static u32 NextRandom() {
    static u32 state = 0;
    if (state == 0) {
        state = OSGetTick() | 1;
    }
    state ^= state << 13;
    state ^= state >> 17;
    state ^= state << 5;
    return state;
}

static u32 GetMaxTeamSize() {
    switch (Settings::getSetting<Settings::Setting::BTTeamSize>()) {
    case Settings::BTTeamSize::FFA:
        return 1;
    case Settings::BTTeamSize::Two:
        return 2;
    case Settings::BTTeamSize::Three:
        return 3;
    case Settings::BTTeamSize::Four:
        return 4;
    case Settings::BTTeamSize::Six:
        return 6;
    default: {
        const u32 sizes[] = {1, 2, 3, 4, 6};
        return sizes[NextRandom() % std::size(sizes)];
    }
    }
}

// Like mkw-sp's TeamConfirmPage::prepareOfflineSingle: random teams of (nearly) equal size, kept
// for every battle of the session.
static void AssignTeams(System::RaceConfig::Scenario &menuScenario) {
    u32 maxTeamSize = GetMaxTeamSize();
    menuScenario.spMaxTeamSize = maxTeamSize;
    if (maxTeamSize < 2) {
        return;
    }

    u32 playerCount = 12;
    u32 teamCount = (playerCount + maxTeamSize - 1) / maxTeamSize;
    maxTeamSize = (playerCount + teamCount - 1) / teamCount;
    u32 teamSizes[6]{};
    for (u32 i = 0; i < playerCount; i++) {
        u32 teamId;
        do {
            teamId = NextRandom() % teamCount;
        } while (teamSizes[teamId] >= maxTeamSize);
        teamSizes[teamId]++;
        menuScenario.players[i].spTeam = teamId;
    }
}

void BattleModeSelectPage::onInit() {
    REPLACED(onInit)();
}

void BattleModeSelectPage::onButtonFront(const PushButton *button) {
    auto *menu = reinterpret_cast<MenuPage *>(this);

    if (button->m_index == -100) {
        menu->onBackButtonFront(button);
        return;
    }

    auto &menuScenario = System::RaceConfig::Instance()->menuScenario();
    switch (button->m_index) {
    case 0: // Balloon battle
        menuScenario.battleType = 0;
        AssignTeams(menuScenario);
        break;
    case 1: // Coin runners
        menuScenario.battleType = 1;
        AssignTeams(menuScenario);
        break;
    case 2: { // Rules (BattleSetting), whose OK comes back here, like in the game
        auto *section = SectionManager::Instance()->currentSection();
        if (auto *battleSettingPage = section->page(PageId::BattleSetting)->downcast<MenuPage>()) {
            battleSettingPage->m_prevId = PageId::BattleModeSelect;
        }
        menu->startReplace(PageId::BattleSetting, button);
        return;
    }
    default:
        break;
    }

    auto *section = SectionManager::Instance()->currentSection();
    if (auto *characterSelectPage = section->page(PageId::CharacterSelect)->downcast<MenuPage>()) {
        characterSelectPage->m_prevId = PageId::BattleModeSelect;
    }
    menu->startReplace(PageId::CharacterSelect, button);
}

} // namespace UI