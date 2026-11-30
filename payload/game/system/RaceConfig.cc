#include "RaceConfig.hh"

#include <cstring>

namespace System {

RaceConfig::Scenario &RaceConfig::raceScenario() {
    return m_raceScenario;
}

RaceConfig::Scenario &RaceConfig::menuScenario() {
    return m_menuScenario;
}

u8 (&RaceConfig::ghostBuffers())[2][11][0x2800] {
    return m_ghostBuffers;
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

RaceConfig *RaceConfig::Instance() {
    return s_instance;
}

} // namespace System

extern "C" void RaceConfigScenario_resetGhostPlayerTypes(System::RaceConfig::Scenario *self) {
    for (u32 i = 1; i < 12; i++) {
        self->players[i].type = System::RaceConfig::Player::Type::None;
    }
}