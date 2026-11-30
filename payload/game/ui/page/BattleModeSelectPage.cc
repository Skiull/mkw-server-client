// See LICENSE-mkw-sp

#include "BattleModeSelectPage.hh"

#include "game/system/RaceConfig.hh"
#include "game/ui/SectionManager.hh"
#include "game/ui/page/MenuPage.hh"
#include "game/ui/page/SettingsPage.hh"

namespace UI {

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
        break;
    case 1: // Coin runners
        menuScenario.battleType = 1;
        break;
    case 2: { // SP Settings button (if present in brctr)
        auto *section = SectionManager::Instance()->currentSection();
        auto *settingsPage = section->page<PageId::MenuSettings>();
        settingsPage->configure(nullptr, PageId::BattleModeSelect);
        menu->startReplace(PageId::MenuSettings, button);
        return;
    }
    default:
        break;
    }

    // Vanilla: mode pick → BattleSetting (rules) → CharacterSelect (game handles the next hop).
    auto *section = SectionManager::Instance()->currentSection();
    auto *battleSettingPage = section->page(PageId::BattleSetting)->downcast<MenuPage>();
    if (battleSettingPage) {
        battleSettingPage->m_prevId = PageId::BattleModeSelect;
        menu->startReplace(PageId::BattleSetting, button);
        return;
    }

    menu->startReplace(PageId::CharacterSelect, button);
}

} // namespace UI
