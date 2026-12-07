// Optimized for size: the payload must stay below the loader at 0x80b00000 (see sp/crtsavres.S).
#pragma GCC optimize("Os")

#include "AwardPage.hh"

#include "game/system/RaceConfig.hh"

#include <sp/InsertionSort.hh>

#include <algorithm>
#include <array>
#include <cstdio>
#include <numeric>

namespace UI {

AwardPage::AwardPage() = default;

AwardPage::~AwardPage() = default;

void AwardPage::onInit() {
    m_inputManager.init(0x1, false);
    setInputManager(&m_inputManager);

    initConfig();
    const auto &awardsScenario = System::RaceConfig::Instance()->awardsScenario();
    bool isWin = awardsScenario.cameraMode >= 7 && awardsScenario.cameraMode <= 10;
    u32 maxTeamSize = awardsScenario.spMaxTeamSize;
    bool isTeams = maxTeamSize >= 2;
    u32 teamCount = isTeams ? (m_playerCount + maxTeamSize - 1) / maxTeamSize : 0;

    initChildren(2 + m_playerCount + teamCount);
    insertChild(0, &m_cupDisplay, 0);
    insertChild(1, &m_congratulations, 0);
    for (size_t i = 0; i < m_playerCount; i++) {
        insertChild(2 + i, &m_items[i], 0);
    }
    for (size_t i = 0; i < teamCount; i++) {
        insertChild(2 + m_playerCount + i, &m_teams[i], 0);
    }

    m_cupDisplay.load("award", isWin ? "AwardTypeWin" : "AwardTypeLose", "Type", nullptr);
    m_congratulations.load(isWin, isTeams && awardsScenario.draw, isTeams);
    u32 positionBase = isTeams ? (maxTeamSize == 6 ? 0 : 5 - maxTeamSize) : 4;
    for (size_t i = 0; i < m_playerCount; i++) {
        m_items[i].load(positionBase * 12 + i, isWin, false);
    }
    for (size_t i = 0; i < teamCount; i++) {
        char variant[0x20];
        u32 positionId = positionBase * 6 + i;
        snprintf(variant, std::size(variant), "Pos%u", positionId);
        m_teams[i].load("award", isWin ? "AwardTeamWin" : "AwardTeamLose", variant, nullptr);
        m_teams[i].setMessageAll(1032);
    }

    m_inputManager.setHandler(MenuInputManager::InputId::Front, &m_onFront, false);

    initBattleType();
    initBattleCongratulations();
    initBattleItems();
    initBattleTeams();
    initCup();
}

void AwardPage::initBattleType() {
    const auto &awardsScenario = System::RaceConfig::Instance()->awardsScenario();
    u32 messageId = 9999;
    MessageInfo info = {};
    const char *srcPane = nullptr;
    if (awardsScenario.battleType == 0) {
        messageId = 0x587;
        srcPane = "icon_09_balloon";
    } else if (awardsScenario.battleType == 1) {
        messageId = 0x588;
        srcPane = "icon_10_coin";
    }
    m_cupDisplay.setPicture("cup_icon", srcPane);
    m_cupDisplay.setMessage("cup_name", messageId, &info);
}

void AwardPage::initBattleCongratulations() {
    const auto &awardsScenario = System::RaceConfig::Instance()->awardsScenario();
    if (awardsScenario.spMaxTeamSize < 2) {
        m_congratulations.setMessageAll(m_bestRank < 4 ? 1218 + m_bestRank : 1222);
        return;
    }

    bool isWin = awardsScenario.cameraMode >= 7 && awardsScenario.cameraMode <= 10;
    if (isWin) {
        auto *winningPlayer = std::min_element(std::begin(awardsScenario.players),
                std::end(awardsScenario.players),
                [&](auto &p0, auto &p1) { return p0.rank < p1.rank; });
        m_congratulations.setMessageAll(10284 + winningPlayer->spTeam);
    } else if (awardsScenario.draw) {
        m_congratulations.setMessageAll(1218);
    } else {
        m_congratulations.setMessageAll(1222);
    }
}

void AwardPage::initBattleItems() {
    const auto &awardsScenario = System::RaceConfig::Instance()->awardsScenario();
    if (awardsScenario.spMaxTeamSize < 2) {
        for (size_t i = 0; i < m_playerCount; i++) {
            m_items[awardsScenario.players[i].rank - 1].refresh(i, false, m_localPlayerCount > 1);
        }
        return;
    }

    std::array<u32, 12> playerIds{};
    std::iota(playerIds.begin(), playerIds.begin() + m_playerCount, 0);
    SP::InsertionSort(playerIds.data(), m_playerCount, [&](u32 i0, u32 i1) {
        return awardsScenario.players[i0].score > awardsScenario.players[i1].score;
    });
    std::array<u32, 12> soloRanks{};
    for (size_t i = 0; i < m_playerCount; i++) {
        soloRanks[playerIds[i]] = i + 1;

        u32 score = awardsScenario.players[playerIds[i]].score;
        for (size_t j = i; j-- > 0 && awardsScenario.players[playerIds[j]].score == score;) {
            soloRanks[playerIds[i]] = j + 1;
        }
    }
    for (size_t i = 0; i < m_playerCount; i++) {
        m_items[awardsScenario.players[i].rank - 1].refresh(i, m_localPlayerCount > 1,
                soloRanks[i]);
    }
}

void AwardPage::initBattleTeams() {
    const auto &awardsScenario = System::RaceConfig::Instance()->awardsScenario();
    u32 maxTeamSize = awardsScenario.spMaxTeamSize;
    if (maxTeamSize < 2) {
        return;
    }
    u32 teamCount = (m_playerCount + maxTeamSize - 1) / maxTeamSize;

    std::array<u32, 6> teamScores{};
    for (u32 playerId = 0; playerId < m_playerCount; playerId++) {
        u32 teamId = awardsScenario.players[playerId].spTeam;
        teamScores[teamId] += awardsScenario.players[playerId].score;
    }
    std::array<u32, 6> teamIds{};
    std::iota(teamIds.begin(), teamIds.begin() + teamCount, 0);
    SP::InsertionSort(teamIds.data(), teamCount,
            [&](u32 i0, u32 i1) { return teamScores[i0] > teamScores[i1]; });
    for (u32 i = 0; i < teamCount; i++) {
        MessageInfo info{};
        info.intVals[0] = teamScores[teamIds[i]];
        info.messageIds[0] = 1301 + i;
        for (size_t j = i; j-- > 0 && teamScores[teamIds[j]] == teamScores[teamIds[i]];) {
            info.messageIds[0] = 1301 + j;
        }
        m_teams[i].setMessageAll(10290 + teamIds[i], &info);
    }
}

} // namespace UI
