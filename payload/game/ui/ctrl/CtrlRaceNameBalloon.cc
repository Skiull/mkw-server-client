#include "CtrlRaceNameBalloon.hh"
#include "CtrlRaceResult.hh"

#include "game/net/NetManager.hh"
#include "game/system/RaceConfig.hh"
#include "game/ui/SectionManager.hh"
#include "game/ui/TeamColors.hh"
#include "game/ui/page/RacePage.hh"

#include <sp/TimeTrialCheats.hh>

#include <sp/net/mkw_server/packets/LoungeRanks.hh>

namespace UI {

namespace {

// Rank pictures in the tag (tools/extract_name_tag.py), in Lounge rank order.
const char *const RANK_PANES[] = {"rank_iron", "rank_copper", "rank_bronze", "rank_silver",
        "rank_gold", "rank_platinum", "rank_emerald", "rank_ruby", "rank_diamond", "rank_pearl",
        "rank_master", "rank_grandmaster"};

bool isOnlineRace() {
    auto mode = static_cast<s32>(System::RaceConfig::Instance()->raceScenario().gameMode);
    return mode >= 7 && mode <= 10;
}

} // namespace

// Shows player playerId's Lounge rank picture in place of the star rank (handle_text), if
// they chose to show it. Layouts without the rank pictures (CPU tags) are left alone.
static void showLoungeRank(LayoutUIControl &control, nw4r::lyt::Pane *firstRankPane, u32 playerId) {
    if (firstRankPane == nullptr) {
        return;
    }
    s32 rank = -1;
    auto *net = Net::NetManager::Instance();
    if (net != nullptr && playerId < 12 && isOnlineRace()) {
        rank = MKWServer::loungeRankOfAid(net->aidOfPlayer(playerId));
    }
    for (u32 r = 0; r < std::size(RANK_PANES); r++) {
        control.setPaneVisible(RANK_PANES[r], static_cast<s32>(r) == rank);
    }
    if (rank >= 0) {
        control.setPaneVisible("handle_text", false);
    }
}

void CtrlRaceNameBalloon::refresh(u32 playerId) {
    REPLACED(refresh)(playerId);
    showLoungeRank(*this, m_mainLayout.findPaneByName(RANK_PANES[0]), playerId);
    refreshGhostText(playerId);
}

// Ghost tag content (port of mkw-sp's TAGhostTagContent), offline Time Trials only. The game
// has just written the ghost's Mii name; replace it with its time or date if chosen.
void CtrlRaceNameBalloon::refreshGhostText(u32 playerId) {
    if (playerId >= 12 || !SP::IsOfflineTimeTrial()) {
        return;
    }
    const auto &scenario = System::RaceConfig::Instance()->raceScenario();
    if (scenario.players[playerId].type != System::RaceConfig::Player::Type::Ghost) {
        return;
    }
    auto content = Settings::getSetting<Settings::Setting::TAGhostTagContent>();
    if (content == Settings::TAGhostTagContent::Name) {
        return;
    }
    // Player 0 is the first ghost in a replay, otherwise the ghosts race from player 1.
    bool isReplay = scenario.players[0].type == System::RaceConfig::Player::Type::Ghost;
    u32 index = isReplay ? playerId : playerId - 1;
    if (scenario.ghostBuffer == nullptr || index >= std::size(*scenario.ghostBuffer)) {
        return;
    }
    const u8 *header = (*scenario.ghostBuffer)[index];
    if (header[0] != 'R' || header[1] != 'K' || header[2] != 'G' || header[3] != 'D') {
        return;
    }
    MessageInfo info{};
    if (content == Settings::TAGhostTagContent::Date) {
        // Bits from the top of 0x8: vehicle 6, character 6, year 7, month 4, day 5.
        u32 word = header[8] << 24 | header[9] << 16 | header[10] << 8 | header[11];
        info.intVals[0] = 2000 + (word >> 13 & 0x7f);
        info.intVals[1] = word >> 9 & 0xf;
        info.intVals[2] = word >> 4 & 0x1f;
        setMessage("chara_name", 10145, &info);
        return;
    }
    // Finish time at 0x4: minutes 7 bits, seconds 7, milliseconds 10.
    info.intVals[0] = header[4] >> 1;
    info.intVals[1] = (header[4] & 1) << 6 | header[5] >> 2;
    info.intVals[2] = (header[5] & 3) << 8 | header[6];
    bool leadingZeroes = content == Settings::TAGhostTagContent::Time;
    setMessage("chara_name", leadingZeroes ? 1400 : 10144, &info);
}

// Ghost tag visibility (port of mkw-sp's TAGhostTagVisibility), offline Time Trials only.
void CtrlRaceNameBalloon::calcSelf() {
    REPLACED(calcSelf)();
    if (!getVisible() || !SP::IsOfflineTimeTrial()) {
        return;
    }
    auto *racePage = RacePage::Instance();
    if (racePage == nullptr) {
        return;
    }
    // The camera follows a newly watched racer 1 frame late: hide the tags for that frame.
    u32 lastWatchedPlayerId = racePage->lastWatchedPlayerId();
    if (racePage->watchedPlayerId() != lastWatchedPlayerId) {
        setVisible(false);
        return;
    }
    switch (Settings::getSetting<Settings::Setting::TAGhostTagVisibility>()) {
    case Settings::TAGhostTagVisibility::None:
        setVisible(false);
        break;
    case Settings::TAGhostTagVisibility::Watched:
        setVisible(static_cast<u32>(m_playerId) == lastWatchedPlayerId);
        break;
    default:
        break;
    }
}

BalloonManager::BalloonManager() : m_namePositions(new Vec3[12]) {}

BalloonManager::~BalloonManager() = default;

void BalloonManager::dt(s32 type) {
    if (type > 0) {
        delete this;
    } else {
        this->~BalloonManager();
    }
}

void BalloonManager::init(u8 localPlayerId) {
    m_localPlayerId = localPlayerId;
    for (size_t i = 0; i < std::size(m_playerIds); i++) {
        m_playerIds[i] = -1;
    }
    for (size_t i = 0; i < std::size(m_nameIsEnabled); i++) {
        m_nameIsEnabled[i] = false;
    }
}

void BalloonManager::addNameControl(CtrlRaceNameBalloon * /* nameControl */) {
    m_nameCount++;
}

const char *CtrlRaceResult::getFileName() {
    auto sectionId = SectionManager::Instance()->currentSection()->id();
    if (sectionId >= SectionId::Battle1P && sectionId <= SectionId::Battle4P) {
        return "ResultVS";
    }
    return REPLACED(getFileName)();
}

void CtrlRaceResult::refreshRankIconsColor(u32 rank, u32 playerId) {
    REPLACED(refreshRankIconsColor)(rank, playerId);
    showLoungeRank(*this, m_mainLayout.findPaneByName(RANK_PANES[0]), playerId);

    // Offline team battles: color the row with the player's team (from mkw-sp).
    auto *raceConfig = System::RaceConfig::Instance();
    const auto &raceScenario = raceConfig->raceScenario();
    if (!raceConfig->isOfflineBattle() || raceScenario.spMaxTeamSize < 2) {
        return;
    }
    nw4r::lyt::Pane *pane;
    if (raceScenario.players[playerId].type == System::RaceConfig::Player::Type::Local) {
        m_animator.setAnimation(4, 4, 0.0f);
        pane = m_mainLayout.findPaneByName("select_base");
    } else {
        pane = m_mainLayout.findPaneByName("team_color_c");
        if (pane) {
            pane->m_alpha = 150;
        }
    }
    if (!pane) {
        return;
    }
    pane->m_visible = true;
    if (auto *material = pane->getMaterial()) {
        auto color = TeamColors::Get(raceScenario.players[playerId].spTeam);
        material->tevColors[0] = {color.r, color.g, color.b, color.a};
        material->tevColors[1] = {color.r, color.g, color.b, color.a};
    }
}

} // namespace UI

// Called from CtrlRaceNameBalloon.S.
extern "C" u32 Settings_GetTAGhostTagVisibility() {
    return static_cast<u32>(Settings::getSetting<Settings::Setting::TAGhostTagVisibility>());
}
