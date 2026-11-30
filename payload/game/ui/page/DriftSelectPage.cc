// See LICENSE-mkw-sp

#include "DriftSelectPage.hh"

#include "game/system/RaceConfig.hh"
#include "game/ui/SectionManager.hh"
#include "game/ui/page/MenuPage.hh"

namespace UI {

void DriftSelectPage::onButtonFront(PushButton *button, u32 localPlayerId) {
    // Vanilla routes OfflineBT to BattleCupSelect. Always use CourseSelect for VS/BT/TA.
    if (button->m_index == 0 || button->m_index == 1) {
        auto *sectionManager = SectionManager::Instance();
        auto *section = sectionManager->currentSection();
        auto sectionId = section->id();

        if (Section::GetSceneId(sectionId) != System::SceneId::Globe) {
            auto &menuScenario = System::RaceConfig::Instance()->menuScenario();
            if (menuScenario.isVs() || menuScenario.isBattle()) {
                sectionManager->registeredPadManager().setDriftIsAuto(0, button->m_index != 0);
                sectionManager->globalContext()->m_driftModes[0] =
                        static_cast<u32>(button->m_index) + 1;
                reinterpret_cast<MenuPage *>(this)->startReplace(PageId::CourseSelect, button);
                return;
            }
        }
    }

    REPLACED(onButtonFront)(button, localPlayerId);
}

} // namespace UI
