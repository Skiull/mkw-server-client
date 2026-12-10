#include "RaceMode.hh"

#include "game/system/RaceConfig.hh"

namespace System {

// Teammates in offline team battles don't hurt each other. Online battle keeps vanilla rules.
static bool IsOfflineTeamHit(u32 sender, u32 receiver) {
    auto *raceConfig = RaceConfig::Instance();
    return raceConfig->isOfflineBattle() && raceConfig->isSameTeam(sender, receiver);
}

bool TimeAttackRaceMode::canEndRace() {
    if (!REPLACED(canEndRace)()) {
        return false;
    }
    const auto &raceScenario = RaceConfig::Instance()->raceScenario();
    if (raceScenario.players[0].type != RaceConfig::Player::Type::Ghost) {
        return true; // Not watching ghosts
    }
    for (u32 i = 0; i < raceScenario.playerCount; i++) {
        if (raceScenario.players[i].type != RaceConfig::Player::Type::None &&
                !m_raceManager->player(i)->hasFinished()) {
            return false;
        }
    }
    return true;
}

void BalloonBattleRaceMode::onRemoveHit(u32 sender, u32 receiver) {
    if (IsOfflineTeamHit(sender, receiver)) {
        onRemoveHit(receiver);
        return;
    }

    REPLACED(onRemoveHit)(sender, receiver);
}

void BalloonBattleRaceMode::onMoveHit(u32 sender, u32 receiver) {
    if (IsOfflineTeamHit(sender, receiver)) {
        return;
    }

    REPLACED(onMoveHit)(sender, receiver);
}

void CoinBattleRaceMode::onRemoveHit(u32 sender, u32 receiver) {
    if (IsOfflineTeamHit(sender, receiver)) {
        onRemoveHit(receiver);
        return;
    }

    REPLACED(onRemoveHit)(sender, receiver);
}

void CoinBattleRaceMode::onMoveHit(u32 sender, u32 receiver) {
    if (IsOfflineTeamHit(sender, receiver)) {
        return;
    }

    REPLACED(onMoveHit)(sender, receiver);
}

} // namespace System