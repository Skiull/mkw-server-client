#include "EnemyManager.hh"

#include "game/system/RaceConfig.hh"

namespace Enemy {

EnemyManager *EnemyManager::Instance() {
    return s_instance;
}

// Offline battle has no CPU enemies in the release; every other mode keeps vanilla behaviour.
bool EnemyManager::IsOfflineBattle() {
    if (System::RaceConfig::Instance()->raceScenario().gameMode == System::RaceConfig::GameMode::OfflineBT) {
        return false;
    }

    return REPLACED(IsOfflineBattle)();
}

} // namespace Enemy