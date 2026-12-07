// Optimized for size: the payload must stay below the loader at 0x80b00000 (see sp/crtsavres.S).
#pragma GCC optimize("Os")

// See LICENSE-mkw-sp

#include "SingleTopPage.hh"

#include "game/system/RaceConfig.hh"
#include "game/ui/SectionManager.hh"
#include "game/ui/page/BattleModeSelectPage.hh"
#include "game/ui/page/CourseSelectPage.hh"
#include "game/ui/page/MenuPage.hh"
#include "game/ui/page/SettingsPage.hh"

#include <sp/VanillaTimeTrial.hh>
#include <sp/settings/Settings.hh>

namespace UI {

SingleTopPage::SingleTopPage() = default;

SingleTopPage::~SingleTopPage() = default;

PageId SingleTopPage::getReplacement() {
    return m_replacement;
}

void SingleTopPage::onInit() {
    m_inputManager.init(0x1, false);
    setInputManager(&m_inputManager);
    m_inputManager.setWrappingMode(MultiControlInputManager::WrappingMode::Neither);

    initChildren(8);
    insertChild(0, &m_pageTitleText, 0);
    insertChild(1, &m_settingsButton, 0);
    insertChild(2, &m_taButton, 0);
    insertChild(3, &m_practiceButton, 0);
    insertChild(4, &m_vsButton, 0);
    insertChild(5, &m_btButton, 0);
    insertChild(6, &m_instructionText, 0);
    insertChild(7, &m_backButton, 0);

    m_pageTitleText.load(false);
    m_settingsButton.load("button", "SettingsButton", "Option", 0x1, false, false);
    m_taButton.load("button", "SingleTopNoMR", "ButtonTA", 0x1, false, false);
    m_practiceButton.load("button", "SingleTopNoMR", "ButtonPractice", 0x1, false, false);
    m_vsButton.load("button", "SingleTopNoMR", "ButtonVS", 0x1, false, false);
    m_btButton.load("button", "SingleTopNoMR", "ButtonBT", 0x1, false, false);
    m_instructionText.load();
    m_backButton.load("button", "Back", "ButtonBack", 0x1, false, true);

    m_inputManager.setHandler(MenuInputManager::InputId::Back, &m_onBack, false, false);
    m_settingsButton.setFrontHandler(&m_onSettingsButtonFront, false);
    m_settingsButton.setSelectHandler(&m_onSettingsButtonSelect, false);
    m_taButton.setFrontHandler(&m_onTAButtonFront, false);
    m_taButton.setSelectHandler(&m_onTAButtonSelect, false);
    m_practiceButton.setFrontHandler(&m_onPracticeButtonFront, false);
    m_practiceButton.setSelectHandler(&m_onPracticeButtonSelect, false);
    m_vsButton.setFrontHandler(&m_onVSButtonFront, false);
    m_vsButton.setSelectHandler(&m_onVSButtonSelect, false);
    m_btButton.setFrontHandler(&m_onBTButtonFront, false);
    m_btButton.setSelectHandler(&m_onBTButtonSelect, false);
    m_backButton.setFrontHandler(&m_onBackButtonFront, false);
    m_backButton.setSelectHandler(&m_onBackButtonSelect, false);

    m_pageTitleText.setMessage(2011);
    m_taButton.selectDefault(0);
    m_instructionText.setMessage(10202);
}

void SingleTopPage::onActivate() {
    m_replacement = PageId::None;
    if (anim() == Anim::Next) {
        m_taButton.selectDefault(0);
        onTAButtonSelect(&m_taButton, 0);
    }

    auto &menuScenario = System::RaceConfig::Instance()->menuScenario();
    menuScenario.modeFlags &= ~6u;
}

void SingleTopPage::onBack(u32 /* localPlayerId */) {
    onBackCommon(0);
}

void SingleTopPage::onSettingsButtonFront(PushButton *button, u32 /* localPlayerId */) {
    auto *section = SectionManager::Instance()->currentSection();
    auto *settingsPage = section->page<PageId::MenuSettings>();
    settingsPage->configure(nullptr, PageId::SingleTop);

    m_replacement = PageId::MenuSettings;
    startReplace(Anim::Next, button->getDelay());
}

void SingleTopPage::onSettingsButtonSelect(PushButton * /* button */, u32 /* localPlayerId */) {
    m_instructionText.setMessage(10001);
}

void SingleTopPage::startTimeAttack(PushButton *button, bool vanillaMode) {
    SP::SetVanillaTimeTrialSession(vanillaMode);
    Settings::setSetting<Settings::Setting::VanillaMode>(
            vanillaMode ? Settings::VanillaMode::Enable : Settings::VanillaMode::Disable);

    auto *raceConfig = System::RaceConfig::Instance();
    auto &menuScenario = raceConfig->menuScenario();
    menuScenario.gameMode = System::RaceConfig::GameMode::TimeAttack;
    menuScenario.cameraMode = 0;
    raceConfig->applyEngineClass();

    auto *section = SectionManager::Instance()->currentSection();
    section->page<PageId::CourseSelect>()->filter();

    auto *characterSelectPage = section->page(PageId::CharacterSelect)->downcast<MenuPage>();
    assert(characterSelectPage);
    characterSelectPage->m_prevId = PageId::SingleTop;

    m_replacement = PageId::CharacterSelect;
    startReplace(Anim::Next, button->getDelay());
}

void SingleTopPage::onTAButtonFront(PushButton *button, u32 /* localPlayerId */) {
    startTimeAttack(button, true);
}

void SingleTopPage::onTAButtonSelect(PushButton * /* button */, u32 /* localPlayerId */) {
    m_instructionText.setMessage(10202);
}

void SingleTopPage::onPracticeButtonFront(PushButton *button, u32 /* localPlayerId */) {
    startTimeAttack(button, false);
}

void SingleTopPage::onPracticeButtonSelect(PushButton * /* button */, u32 /* localPlayerId */) {
    m_instructionText.setMessage(10201);
}

void SingleTopPage::onVSButtonFront(PushButton *button, u32 /* localPlayerId */) {
    SP::SetVanillaTimeTrialSession(false);

    auto *raceConfig = System::RaceConfig::Instance();
    auto &menuScenario = raceConfig->menuScenario();
    menuScenario.gameMode = System::RaceConfig::GameMode::OfflineVS;
    menuScenario.cameraMode = 5;
    raceConfig->applyEngineClass();

    auto *section = SectionManager::Instance()->currentSection();
    section->page<PageId::CourseSelect>()->filter();

    // Vanilla: Solo / Team VS first, then VSSetting (class / CPU / items).
    auto *vsSelectPage = section->page(PageId::VSSelect)->downcast<MenuPage>();
    assert(vsSelectPage);
    vsSelectPage->m_prevId = PageId::SingleTop;

    m_replacement = PageId::VSSelect;
    startReplace(Anim::Next, button->getDelay());
}

void SingleTopPage::onVSButtonSelect(PushButton * /* button */, u32 /* localPlayerId */) {
    m_instructionText.setMessage(3052);
}

void SingleTopPage::onBTButtonFront(PushButton *button, u32 /* localPlayerId */) {
    SP::SetVanillaTimeTrialSession(false);

    auto *raceConfig = System::RaceConfig::Instance();
    auto &menuScenario = raceConfig->menuScenario();
    menuScenario.gameMode = System::RaceConfig::GameMode::OfflineBT;
    menuScenario.cameraMode = 5;
    // Clear stale VS team bits; battle is always teams in vanilla.
    menuScenario.modeFlags &= ~6u;
    raceConfig->applyEngineClass();

    auto *section = SectionManager::Instance()->currentSection();
    section->page<PageId::CourseSelect>()->filter();

    // Vanilla order: Balloon / Coin / Rules (BattleModeSelect), then the characters. The rules
    // (BattleSetting) are opened from there and return to it.
    auto *battleModeSelectPage = section->page<PageId::BattleModeSelect>();
    assert(battleModeSelectPage);
    battleModeSelectPage->prevId() = PageId::SingleTop;

    m_replacement = PageId::BattleModeSelect;
    startReplace(Anim::Next, button->getDelay());
}

void SingleTopPage::onBTButtonSelect(PushButton * /* button */, u32 /* localPlayerId */) {
    m_instructionText.setMessage(3054);
}

void SingleTopPage::onBackButtonFront(PushButton *button, u32 /* localPlayerId */) {
    onBackCommon(button->getDelay());
}

void SingleTopPage::onBackButtonSelect(PushButton * /* button */, u32 /* localPlayerId */) {
    m_instructionText.setMessage(0);
}

void SingleTopPage::onBackCommon(f32 delay) {
    m_replacement = PageId::PackSelect;
    startReplace(Anim::Prev, delay);
}

} // namespace UI
