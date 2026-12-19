// See LICENSE-mkw-sp

#include "Section.hh"

#include "game/system/RaceConfig.hh"
#include "game/ui/AwardPage.hh"
#include "game/ui/GhostManagerPage.hh"
#include "game/ui/TimeAttackGhostListPage.hh"
#include "game/ui/page/CourseSelectPage.hh"
#include "game/ui/page/LeaderboardPage.hh"
#include "game/ui/page/PackSelectPage.hh"
#include "game/ui/page/ReplayListPage.hh"
#include "game/ui/page/ResultTeamTotalPage.hh"
#include "game/ui/page/SettingsPage.hh"
#include "game/ui/page/SingleTopPage.hh"
#include "game/ui/page/WifiMenuTopPage.hh"

namespace UI {

// Section whose addPage is running, for createPage (see there).
static SectionId s_creatingSectionId = SectionId::Max;

// Online menu sections (WifiSingle 0x55 and later). Offline ones come before.
static bool isOnlineSection(SectionId id) {
    return id >= SectionId::WifiSingle && id < SectionId::Max;
}

static bool isOfflineBattleSection(SectionId id) {
    return id >= SectionId::Battle1P && id <= SectionId::Battle4P;
}

Page *Section::page(PageId pageId) {
    const auto id = static_cast<size_t>(pageId);
    if (id < StandardPageCount()) {
        return m_pages[id];
    }
    // Extended pages are stored in m_pageExtensions, which is laid out immediately after the
    // vanilla Section (0x408). MenuSettings is ExtensionsBegin+1 → slot 0, etc.
    constexpr size_t firstExt = static_cast<size_t>(PageId::ExtensionsBegin) + 1;
    if (id >= firstExt && id - firstExt < ExtendedPageCount()) {
        return m_pageExtensions[id - firstExt];
    }
    return nullptr;
}

bool Section::isPageActive(PageId pageId) const {
    for (u32 i = 0; i < m_activePageCount; i++) {
        if (m_activePages[i]->id() == pageId) {
            return true;
        }
    }
    return false;
}

Vec2<f32> Section::scaleFor() const {
    return m_scaleFor;
}

void Section::addPage(PageId pageId) {
    std::pair<SectionId, PageId> deletions[] = {
            // clang-format off
            // Keep VSSelect (Solo/Team), VSSetting, and BattleSetting — vanilla offline flow.
            {SectionId::Single, PageId::RaceCourseSelect},
            {SectionId::Single, PageId::BattleCupSelect},
            {SectionId::Single, PageId::BattleCourseSelect},
            {SectionId::SingleSelectVSCourse, PageId::RaceCourseSelect},
            {SectionId::SingleSelectBTCourse, PageId::BattleCupSelect},
            {SectionId::SingleSelectBTCourse, PageId::BattleCourseSelect},
            {SectionId::SingleChangeDriver, PageId::RaceCourseSelect},
            {SectionId::SingleChangeDriver, PageId::BattleCupSelect},
            {SectionId::SingleChangeDriver, PageId::BattleCourseSelect},
            {SectionId::SingleChangeCourse, PageId::RaceCourseSelect},
            {SectionId::SingleChangeCourse, PageId::BattleCupSelect},
            {SectionId::SingleChangeCourse, PageId::BattleCourseSelect},
            {SectionId::Multi, PageId::RaceCourseSelect},
            {SectionId::Multi, PageId::BattleCupSelect},
            {SectionId::Multi, PageId::BattleCourseSelect},
            // Offline battles use the race results instead (see RacePage::getReplacement).
            {SectionId::Battle1P, PageId::ResultBattleUpdate},
            {SectionId::Battle1P, PageId::ResultBattleTotal},
            {SectionId::Battle2P, PageId::ResultBattleUpdate},
            {SectionId::Battle2P, PageId::ResultBattleTotal},
            {SectionId::Battle3P, PageId::ResultBattleUpdate},
            {SectionId::Battle3P, PageId::ResultBattleTotal},
            {SectionId::Battle4P, PageId::ResultBattleUpdate},
            {SectionId::Battle4P, PageId::ResultBattleTotal},
            // clang-format on
    };
    for (const auto &deletion : deletions) {
        if (deletion.first == m_id && deletion.second == pageId) {
            return;
        }
    }

    // init() already set it; addPage is also called on its own (addPages' additions).
    SectionId previous = s_creatingSectionId;
    s_creatingSectionId = m_id;
    REPLACED(addPage)(pageId);
    s_creatingSectionId = previous;
}

void Section::addActivePage(PageId pageId) {
    std::pair<SectionId, PageId> deletions[] = {
            // clang-format off
            {SectionId::Single, PageId::SingleTop},
            {SectionId::SingleSelectBTCourse, PageId::BattleCupSelect},
            {SectionId::SingleSelectBTCourse, PageId::BattleCourseSelect},
            // clang-format on
    };
    for (const auto &deletion : deletions) {
        if (deletion.first == m_id && deletion.second == pageId) {
            return;
        }
    }

    REPLACED(addActivePage)(pageId);
}

void Section::addPages(SectionId id) {
    REPLACED(addPages)(id);

    std::pair<SectionId, PageId> additions[] = {
            // clang-format off
            // Every section with the online menu (after a race, the room is left to the
            // Friend/DC ones), else its buttons open missing pages.
            {SectionId::WifiSingle, PageId::MenuSettings},
            {SectionId::WifiSingle, PageId::MenuLeaderboard},
            {SectionId::WifiSingle, PageId::MenuReplayList},
            {SectionId::WifiSingleDC, PageId::MenuSettings},
            {SectionId::WifiSingleDC, PageId::MenuLeaderboard},
            {SectionId::WifiSingleDC, PageId::MenuReplayList},
            {SectionId::WifiSingleFriend, PageId::MenuSettings},
            {SectionId::WifiSingleFriend, PageId::MenuLeaderboard},
            {SectionId::WifiSingleFriend, PageId::MenuReplayList},
            {SectionId::WifiMulti, PageId::MenuSettings},
            {SectionId::WifiMulti, PageId::MenuLeaderboard},
            {SectionId::WifiMulti, PageId::MenuReplayList},
            {SectionId::WifiMultiDC, PageId::MenuSettings},
            {SectionId::WifiMultiDC, PageId::MenuLeaderboard},
            {SectionId::WifiMultiDC, PageId::MenuReplayList},
            {SectionId::WifiMultiFriend, PageId::MenuSettings},
            {SectionId::WifiMultiFriend, PageId::MenuLeaderboard},
            {SectionId::WifiMultiFriend, PageId::MenuReplayList},
            // Offline races, for the pause menu's Settings button (RaceMenuPage.cc). Not the
            // online race sections: their pause menus keep the game's buttons.
            {SectionId::TA, PageId::MenuSettings},
            {SectionId::VS1P, PageId::MenuSettings},
            {SectionId::VS2P, PageId::MenuSettings},
            {SectionId::VS3P, PageId::MenuSettings},
            {SectionId::VS4P, PageId::MenuSettings},
            {SectionId::TeamVS1P, PageId::MenuSettings},
            {SectionId::TeamVS2P, PageId::MenuSettings},
            {SectionId::TeamVS3P, PageId::MenuSettings},
            {SectionId::TeamVS4P, PageId::MenuSettings},
            {SectionId::Battle1P, PageId::MenuSettings},
            {SectionId::Battle2P, PageId::MenuSettings},
            {SectionId::Battle3P, PageId::MenuSettings},
            {SectionId::Battle4P, PageId::MenuSettings},
            {SectionId::Battle1P, PageId::ResultRaceUpdate},
            {SectionId::Battle1P, PageId::ResultRaceTotal},
            {SectionId::Battle1P, PageId::ResultTeamVSTotal},
            {SectionId::Battle2P, PageId::ResultRaceUpdate},
            {SectionId::Battle2P, PageId::ResultRaceTotal},
            {SectionId::Battle2P, PageId::ResultTeamVSTotal},
            {SectionId::Battle3P, PageId::ResultRaceUpdate},
            {SectionId::Battle3P, PageId::ResultRaceTotal},
            {SectionId::Battle3P, PageId::ResultTeamVSTotal},
            {SectionId::Battle4P, PageId::ResultRaceUpdate},
            {SectionId::Battle4P, PageId::ResultRaceTotal},
            {SectionId::Battle4P, PageId::ResultTeamVSTotal},
            {SectionId::GhostTA, PageId::MenuSettings},
            {SectionId::GhostTAOnline, PageId::MenuSettings},
            // Ghost watch and replay pause menus (RaceMenuPage.cc)
            {SectionId::TAReplay, PageId::MenuSettings},
            {SectionId::GhostReplayChannel, PageId::MenuSettings},
            {SectionId::GhostReplayDownload, PageId::MenuSettings},
            {SectionId::GhostReplay, PageId::MenuSettings},
            // Pack/Course select (offline Single path)
            {SectionId::Single, PageId::PackSelect},
            {SectionId::SingleChangeDriver, PageId::PackSelect},
            {SectionId::SingleChangeCourse, PageId::PackSelect},
            {SectionId::SingleChangeGhostData, PageId::PackSelect},
            {SectionId::Single, PageId::MenuSettings},
            {SectionId::SingleChangeDriver, PageId::MenuSettings},
            {SectionId::SingleChangeCourse, PageId::MenuSettings},
            {SectionId::SingleChangeGhostData, PageId::MenuSettings},
            {SectionId::SingleChangeGhostData, PageId::TimeAttackGhostList},
            {SectionId::SingleSelectBTCourse, PageId::CourseSelect},
            {SectionId::Multi, PageId::PackSelect},
            // clang-format on
    };
    for (const auto &addition : additions) {
        if (addition.first == id) {
            addPage(addition.second);
        }
    }
}

void Section::addActivePages(SectionId id) {
    REPLACED(addActivePages)(id);

    std::pair<SectionId, PageId> additions[] = {
            // clang-format off
            {SectionId::Single, PageId::PackSelect},
            {SectionId::SingleSelectBTCourse, PageId::CourseSelect},
            // clang-format on
    };
    for (const auto &addition : additions) {
        if (addition.first == id) {
            addActivePage(addition.second);
        }
    }
}

Page *Section::createPage(PageId pageId) {
    // The game calls createPage without a Section in r3 (r3 is the page id), so m_id can't be
    // read here. addPage records which section is creating the page.
    const SectionId sectionId = s_creatingSectionId;
    switch (pageId) {
    case PageId::WifiMenuTop:
        return new WifiMenuTopPage;
    case PageId::CourseSelect:
        // Online rooms keep the game's cup page: their course page and vote flow
        // look it up by type, and get nullptr (a crash) for CourseSelectPage. Decided by the
        // section, not the menu scenario: that stays "online" after going back offline.
        if (isOnlineSection(sectionId)) {
            return REPLACED(createPage)(pageId);
        }
        return new CourseSelectPage;
    case PageId::SingleTop:
        return new SingleTopPage;
    case PageId::MenuSettings:
        return new MenuSettingsPage;
    case PageId::MenuLeaderboard:
        return new LeaderboardPage;
    case PageId::MenuReplayList:
        return new ReplayListPage;
    case PageId::PackSelect:
        return new PackSelectPage;
    case PageId::TimeAttackGhostList:
        return new TimeAttackGhostListPage;
    case PageId::GhostManager:
        return new GhostManagerPage;
    case PageId::ResultTeamVSTotal:
        if (isOfflineBattleSection(sectionId)) {
            return new ResultTeamTotalPage;
        }
        return REPLACED(createPage)(pageId);
    case PageId::AwardInterface:
        if (sectionId == SectionId::AwardsBT &&
                System::RaceConfig::Instance()->isOfflineBattleAwards()) {
            return new AwardPage;
        }
        return REPLACED(createPage)(pageId);
    default:
        return REPLACED(createPage)(pageId);
    }
}

void Section::init(SectionId sectionId) {
    m_pageExtensions = {};
    s_creatingSectionId = sectionId;
    REPLACED(init)(sectionId);
    s_creatingSectionId = SectionId::Max;
}

void Section::deinit() {
    // Since we zero out the arrays, we can trust REPLACED(deinit) does not double-free.
    popActivePages(0);
    for (auto *&page : m_pages) {
        if (page == nullptr) {
            continue;
        }
        page->onDeinit();
        // `delete page` would call the *GCC* dtor--which is almost always null!
        page->dt(1);
        page = nullptr;
    }
    for (auto *&page : m_pageExtensions) {
        if (page == nullptr) {
            continue;
        }
        page->onDeinit();
        // `delete page` would call the *GCC* dtor--which is almost always null!
        page->dt(1);
        page = nullptr;
    }
    // We assume it is safe to call SectionInputThing_deinitMaybe even after pages have been
    // deinialized, although usually it is called first.
    REPLACED(deinit)();
}

} // namespace UI
