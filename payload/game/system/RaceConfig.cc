#include "RaceConfig.hh"

#include "game/system/GhostFile.hh"
#include "game/system/InputManager.hh"

#include <cstring>
#include "game/net/NetManager.hh"

#include <sp/net/mkw_server/race_verification/ReplayFile.hh>

namespace System {

bool RaceConfig::Scenario::isOnline() const {
    return gameMode >= Registry::GameMode::OnlinePrivateVS &&
            gameMode <= Registry::GameMode::OnlinePrivateBT;
}

bool RaceConfig::Scenario::isOnlineVS() const {
    return gameMode >= Registry::GameMode::OnlinePrivateVS &&
            gameMode <= Registry::GameMode::OnlinePublicVS;
}

bool RaceConfig::Scenario::isOnlineBattle() const {
    return gameMode >= Registry::GameMode::OnlinePrivateBT &&
            gameMode <= Registry::GameMode::OnlinePublicBT;
}

RaceConfig::Scenario &RaceConfig::raceScenario() {
    return m_raceScenario;
}

RaceConfig::Scenario &RaceConfig::menuScenario() {
    return m_menuScenario;
}

u8 (&RaceConfig::ghostBuffers())[2][11][0x2800] {
    return m_ghostBuffers;
}

void RaceConfig::initRace() {
    if (g_isInReplayMode) {
        initReplay();
    }

    REPLACED(initRace)();

    if (isOfflineBattle()) {
        for (auto &player : m_raceScenario.players) {
            player.team = 2;
        }
    }
}

bool RaceConfig::isSameTeam(u32 p0, u32 p1) const {
    if (m_raceScenario.spMaxTeamSize < 2) {
        return p0 == p1;
    }

    return m_raceScenario.players[p0].spTeam == m_raceScenario.players[p1].spTeam;
}

void RaceConfig::applyEngineClass() {
    m_menuScenario.engineClass = EngineClass::CC150;
    m_menuScenario.modeFlags &= ~1u;
}

void RaceConfig::applyPlayers() {
    // Offline VS/BT: keep locals, fill the rest with CPUs (vanilla 12-player grid), clear leftovers.
    // Without this, stale Online/Ghost types from prior modes can explode MEM1 on scene change.
    u8 minPlayerCount = 12;
    if (m_menuScenario.gameMode == GameMode::TimeAttack) {
        minPlayerCount = 1;
    }

    u8 i = 0;
    for (; i < m_menuScenario.localPlayerCount && i < 12; i++) {
        m_menuScenario.players[i].type = Player::Type::Local;
    }
    if (i == 0) {
        m_menuScenario.players[0].type = Player::Type::Local;
        m_menuScenario.localPlayerCount = 1;
        i = 1;
    }
    for (; i < minPlayerCount; i++) {
        m_menuScenario.players[i].type = Player::Type::CPU;
    }
    for (; i < 12; i++) {
        m_menuScenario.players[i].type = Player::Type::None;
    }
    m_menuScenario.playerCount = minPlayerCount;
}

RaceConfig *RaceConfig::CreateInstance() {
    assert(!s_instance);
    s_instance = new RaceConfig;

    s_instance->m_raceScenario.ghostBuffer = &s_instance->m_ghostBuffers[0];
    s_instance->m_menuScenario.ghostBuffer = &s_instance->m_ghostBuffers[1];
    memset(s_instance->m_ghostBuffers, 0, sizeof(s_instance->m_ghostBuffers));
    return s_instance;
}

void RaceConfig::initReplay() {
    auto *replayFile = MKWServer::ReplayFile::Instance();
    if (!replayFile) {
        SP_LOG("replayFile is nullptr!");
        return;
    }

    auto &header = replayFile->header();
    m_menuScenario.playerCount = header.playerCount;
    m_menuScenario.courseId = header.course;
    m_menuScenario.engineClass = header.engineClass;
    m_menuScenario.gameMode = header.gameMode;
    m_menuScenario.battleType = static_cast<u32>(header.battleType);
    m_menuScenario.modeFlags = static_cast<u32>(header.modeFlags);
    m_menuScenario.seed1 = header.seed1;

    u8 myAid = 0xff;
    for (u8 playerId = 0; playerId < 12; playerId++) {
        auto &playerRecord = replayFile->playerRecord(playerId);
        auto &player = m_menuScenario.players[playerId];
        u8 currPlayerId = playerRecord.playerId;
        if (currPlayerId == 0xff) {
            player.type = Registry::PlayerType::None;
            continue;
        }

        if (currPlayerId == g_playerIdToReplay) {
            myAid = playerRecord.aid;
            auto &aidRecord = replayFile->aidRecord(myAid);
            m_menuScenario.localPlayerCount = aidRecord.localPlayerCount;
            m_menuScenario.screenCount = aidRecord.localPlayerCount;
            m_menuScenario.seed2 = aidRecord.aidConfig.seed2;
            // TODO: Pass in localPlayerId.
            auto *inputManager = System::InputManager::Instance();
            inputManager->setLocalPlayerDriftType(playerRecord.driftType);
            player.type = Registry::PlayerType::Local;
        } else {
            player.type = Registry::PlayerType::Online;
        }

        player.characterId = static_cast<u32>(playerRecord.character);
        player.vehicleId = static_cast<u32>(playerRecord.vehicle);
        player.startingSpot = playerRecord.startingSpot;
        player.team = static_cast<u32>(playerRecord.team);
        player.rankIconId = playerRecord.rankIconId;
        player.prevScore = playerRecord.points;
        player.rating = playerRecord.rating;
    }

    if (myAid == 0xff) {
        SP_LOG("Unable to find myAid for playerId %d (shouldn't happen)", g_playerIdToReplay);
        return;
    }

    Net::NetManager::Instance()->initReplayMMInfo(myAid);
}

RaceConfig *RaceConfig::Instance() {
    return s_instance;
}

// Races without ghosts (VS, battles, online) keep the game's own player setup.
void RaceConfig::ConfigurePlayers(Scenario &scenario, u32 screenCount) {
    bool hasGhosts = false;
    for (u32 i = 0; i < 12; i++) {
        hasGhosts |= scenario.players[i].type == Player::Type::Ghost;
    }
    if (!hasGhosts) {
        REPLACED(ConfigurePlayers)(scenario, screenCount);
        return;
    }

    auto *inputManager = InputManager::Instance();

    for (u32 i = 0; i < 4; i++) {
        scenario.screenPlayerIds[i] = -1;
    }
    // A player can come in with the screen it had before (the Time Trial player that becomes a
    // ghost when watching): clear them, or the screens are never given to anyone.
    for (u32 i = 0; i < 12; i++) {
        scenario.players[i].screenId = -1;
    }

    u8 screenId = 0, ghostProxyId = 0;

    for (u32 i = 0; i < 12; i++) {
        if (scenario.players[i].type == Player::Type::Local) {
            assert(ghostProxyId < 4);

            const Pad *pad = inputManager->playerProxy(ghostProxyId)->pad();
            scenario.players[i].screenId = screenId;
            scenario.players[i].ghostProxyId = ghostProxyId;
            scenario.players[i].controllerId =
                    pad ? pad->getControllerId() : Registry::Controller::None;
            scenario.screenPlayerIds[screenId] = i;

            screenId++;
            ghostProxyId++;
        } else if (scenario.players[i].type == Player::Type::Ghost) {
            u32 ghostId = scenario.players[0].type == Player::Type::Ghost ? i : i - 1;
            const u8 *rawGhostFile = (*scenario.ghostBuffer)[ghostId];

            if (RawGhostFile::IsValid(rawGhostFile)) {
                auto *rawGhostHeader = reinterpret_cast<const RawGhostHeader *>(rawGhostFile);
                bool driftIsAuto = rawGhostHeader->driftIsAuto;
                inputManager->setGhostPad(i, rawGhostFile + 0x88, driftIsAuto);
                scenario.players[i].characterId = rawGhostHeader->characterId;
                scenario.players[i].vehicleId = rawGhostHeader->vehicleId;
                scenario.players[i].controllerId = rawGhostHeader->controllerId;
            } else {
                inputManager->setGhostPad(i, rawGhostFile + 0x88, false);
                scenario.players[i].characterId = 0; // Mario
                scenario.players[i].vehicleId = 1;   // Standard Kart M
                scenario.players[i].controllerId = Registry::Controller::WiiWheel;
            }
        } else {
            scenario.players[i].controllerId = Registry::Controller::None;
        }
    }

    for (u32 i = 0; i < 12 && screenId < screenCount; i++) {
        if (scenario.players[i].type == Player::Type::None) {
            continue;
        }

        if (scenario.players[i].screenId != -1) {
            continue;
        }

        scenario.players[i].screenId = screenId;
        scenario.screenPlayerIds[screenId] = i;

        screenId++;
    }

    // The game's sound code reads the player of every screen: never leave screen 0 empty.
    if (scenario.screenPlayerIds[0] < 0) {
        for (u32 i = 0; i < 12; i++) {
            if (scenario.players[i].type != Player::Type::None) {
                scenario.players[i].screenId = 0;
                scenario.screenPlayerIds[0] = i;
                break;
            }
        }
    }
}

} // namespace System

extern "C" void RaceConfigScenario_resetGhostPlayerTypes(System::RaceConfig::Scenario *self) {
    for (u32 i = 1; i < 12; i++) {
        self->players[i].type = System::RaceConfig::Player::Type::None;
    }
}