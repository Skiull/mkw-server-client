#include "MultiDvdArchive.hh"

#include "game/system/RaceConfig.hh"
#include "game/system/ResourceManager.hh"

extern "C" {
#include <revolution.h>
#include <stdio.h>
}

#include <string_view>

namespace System {

static const char *getBaseLanguageCode() {
    switch (REGION) {
    case REGION_P:
        return "E";
    case REGION_E:
        return "U";
    case REGION_J:
        return "J";
    case REGION_K:
        return "K";
    default:
        assert(false);
    }
}

static const char *getLanguageCode() {
    switch (SCGetLanguage()) {
    case SC_LANG_JAPANESE:
        return "J";
    case SC_LANG_ENGLISH:
        return REGION == REGION_E ? "U" : "E";
    case SC_LANG_SIMP_CHINESE:
    case SC_LANG_TRAD_CHINESE:
        return "E";
    case SC_LANG_GERMAN:
        return "G";
    case SC_LANG_FRENCH:
        return REGION == REGION_E ? "Q" : "F";
    case SC_LANG_SPANISH:
        return REGION == REGION_E ? "M" : "S";
    case SC_LANG_ITALIAN:
        return "I";
    case SC_LANG_DUTCH:
        return "N";
    case SC_LANG_KOREAN:
        return "K";
    default:
        assert(false);
    }
}

void MultiDvdArchive::init() {
    REPLACED(init)();

    if (m_archiveCount <= 1) {
        return;
    }

    snprintf(m_names[1], 0x80, "_Dif.szs");
    m_formats[1] = Format::Double;
}

void MultiDvdArchive::load(const char *path, EGG::Heap *archiveHeap, EGG::Heap *fileHeap,
        u32 r7) {
    // Race/CommonBT has the offline battle balloon model (colored per player or team by
    // BalloonUnit). Every other race, online battle included, keeps the vanilla model.
    // Scene/UI/AwardBT(_lang) have the offline battle awards (free-for-all and our teams), the
    // GP and VS awards keep the vanilla ones. The names are set on every load since these
    // archives are reused for other paths.
    auto *raceConfig = RaceConfig::Instance();
    std::string_view pathSv(path);
    if (m_archiveCount == 5) {
        bool isOfflineBattle =
                raceConfig->menuScenario().gameMode == RaceConfig::GameMode::OfflineBT;
        bool isBattleCommon = isOfflineBattle && pathSv.ends_with("Race/Common");
        snprintf(m_names[2], 0x80, isBattleCommon ? "BT.szs" : "SP.szs");
    } else if (m_archiveCount == 6) {
        bool isBattleAwards =
                raceConfig->isOfflineBattleAwards() && pathSv.ends_with("Scene/UI/Award");
        snprintf(m_names[2], 0x80, isBattleAwards ? "BT.szs" : "SP.szs");
        snprintf(m_names[3], 0x80, isBattleAwards ? "BT_%s.szs" : "SP_%s.szs", getLanguageCode());
    }

    REPLACED(load)(path, archiveHeap, fileHeap, r7);
}

DvdArchive &MultiDvdArchive::archive(u16 i) {
    assert(i < m_archiveCount);
    return m_archives[i];
}

u16 MultiDvdArchive::count() const {
    return m_archiveCount;
}

MultiDvdArchive *MultiDvdArchive::Create(ResourceType type) {
    // the sp title and other assets occasionally load and I have no idea why. but it crashes the
    // game with the current implementation. for now, just return after calling the original
    // function so nothing loads

    switch (type) {
    case ResourceType::Race:
        return new RaceMultiDvdArchive;
    case ResourceType::Course:
        // Use the game's CourseMultiDvdArchive (Absolute C1). Defining our own
        // conflicts with symbols.txt and left init() undeclared → course load fail.
        return REPLACED(Create)(type);
    case ResourceType::Menu:
        return new MenuMultiDvdArchive;
    case ResourceType::Font:
        return new FontMultiDvdArchive;
    default:
        MultiDvdArchive *archive = new MultiDvdArchive(2);
        archive->init();
        return archive;
    }
}

RaceMultiDvdArchive::RaceMultiDvdArchive() : MultiDvdArchive(5) {
    init();
}

RaceMultiDvdArchive::~RaceMultiDvdArchive() = default;

void RaceMultiDvdArchive::init() {
    snprintf(m_names[0], 0x80, ".szs");

    if (SCGetLanguage() == SC_LANG_KOREAN) {
        snprintf(m_names[1], 0x80, "_J.szs");
    } else {
        snprintf(m_names[1], 0x80, "_%s.szs", getLanguageCode());
    }

    // New archives
    snprintf(m_names[2], 0x80, "SP.szs");
    snprintf(m_names[3], 0x80, "_Dif.szs");
    snprintf(m_names[4], 0x80, "_%s_Dif.szs", getLanguageCode());

    for (size_t i = 0; i < 5; i++) {
        m_formats[i] = Format::Double;
    }
}

MenuMultiDvdArchive::MenuMultiDvdArchive() : MultiDvdArchive(6) {
    init();
}

MenuMultiDvdArchive::~MenuMultiDvdArchive() = default;

void MenuMultiDvdArchive::init() {
    if (REGION == REGION_K) {
        snprintf(m_names[0], 0x80, "_R.szs");
    } else {
        snprintf(m_names[0], 0x80, ".szs");
    }

    snprintf(m_names[1], 0x80, "_%s.szs", getBaseLanguageCode());
    snprintf(m_names[2], 0x80, "SP.szs");
    snprintf(m_names[3], 0x80, "SP_%s.szs", getLanguageCode());
    snprintf(m_names[4], 0x80, "_Dif.szs");
    snprintf(m_names[5], 0x80, "_%s_Dif.szs", getLanguageCode());

    for (size_t i = 0; i < 6; i++) {
        m_formats[i] = Format::Double;
    }
}

FontMultiDvdArchive::FontMultiDvdArchive() : MultiDvdArchive(3) {
    init();
}

FontMultiDvdArchive::~FontMultiDvdArchive() = default;

void FontMultiDvdArchive::init() {
    if (REGION == REGION_K) {
        snprintf(m_names[0], 0x80, "/Scene/UI/Font_K.szs");
        snprintf(m_names[1], 0x80, "/Scene/UI/FontSP_R.szs");
    } else {
        snprintf(m_names[0], 0x80, "/Scene/UI/Font.szs");
        snprintf(m_names[1], 0x80, "/Scene/UI/FontSP_K.szs");
    }
    snprintf(m_names[2], 0x80, "/Scene/UI/Font_Dif.szs");

    for (size_t i = 0; i < 3; i++) {
        m_formats[i] = Format::Single;
    }
}

} // namespace System
