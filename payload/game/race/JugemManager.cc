// See LICENSE-mkw-sp

#include "JugemManager.hh"

#include "game/ui/SectionManager.hh"
#include "game/ui/page/RacePage.hh"

namespace Race {

// Ghost replays have one Lakitu per racer (JugemManager.S): only the watched racer's is shown.
void JugemManager::calc() {
    auto sectionId = UI::SectionManager::Instance()->currentSection()->id();
    auto *racePage = UI::RacePage::Instance();
    for (u32 i = 0; i < m_count; i++) {
        if (!m_jugems[i]) {
            continue;
        }

        m_jugems[i]->m_visible = true;
        if (sectionId == UI::SectionId::GhostReplay && racePage &&
                m_jugems[i]->getPlayerId() != racePage->watchedPlayerId()) {
            m_jugems[i]->m_visible = false;
        }

        m_jugems[i]->calc();
    }
}

void JugemManager::setVisible(u32 playerId, bool visible) {
    for (u32 i = 0; i < m_count; i++) {
        if (m_jugems[i] && m_jugems[i]->getPlayerId() == playerId) {
            m_jugems[i]->setVisible(visible && m_jugems[i]->m_visible);
            return;
        }
    }
}

JugemManager *JugemManager::Instance() {
    return s_instance;
}

} // namespace Race
