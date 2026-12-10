#pragma once

#include <Common.hh>

#include "game/ui/RegisteredPadManager.hh"
#include "game/ui/Section.hh"
#include "game/ui/SectionParams.hh"

namespace UI {

class SectionManager {
public:
    SectionId currentSectionId() {
        return currentSection()->id();
    }

    Section *currentSection() {
        return m_currentSection;
    }

    void REPLACED(createSection)();
    REPLACE void createSection();

    // 0x80634e44
    // Called upon boot.
    // Hooked to change the section to boot for replay builds.
    REPLACE void init();
    void REPLACED(init)();

    u8 getLocalPlayerCount() const;

    // What Page::changeSection calls (PAL 0x806024b0): the next section and its animation
    // (-1 none, 0 next, 1 prev), then start the change after delayFrames.
    void setNextSection(SectionId id, s32 anim);
    void startChangeSection(s32 delayFrames, s32 color);

    // mkw-sp calls this the GlobalContext (menu selections kept across pages).
    SectionParams *sectionParams() {
        return m_sectionParams;
    }

    SectionParams *globalContext() {
        return m_sectionParams;
    }

    RegisteredPadManager &registeredPadManager() {
        return m_registeredPadManager;
    }

    // Frames left before a requested section change starts (Fast Menu Transitions sets it
    // to 1: the "Faster Menu Navigation" code's li r0, 0 at PAL 0x80635670).
    u32 &changeTimer() {
        return m_changeTimer;
    }

    static SectionManager *Instance() {
        return s_instance;
    }

private:
    Section *m_currentSection;
    SectionId m_bootSectionId;
    u8 _08[0x0c - 0x08];
    SectionId m_nextSectionId;
    SectionId m_lastSectionId;
    u32 m_currentAnimDir;
    u32 m_nextAnimDir;
    u32 m_changeTimer;
    bool m_firstLoad;
    u8 _21[0x2C - 0x21];
    s32 m_transitionFrame;
    u32 m_state;
    RegisteredPadManager m_registeredPadManager;
    u8 _90[0x98 - 0x90];
    SectionParams *m_sectionParams;

    static SectionManager *s_instance;
};
static_assert(sizeof(SectionManager) == 0x9c);

} // namespace UI