// See LICENSE-mkw-sp

#include "KartObjectManager.hh"

#include "game/effect/EffectManager.hh"
#include "game/race/Driver.hh"
#include "game/sound/KartSound.hh"
#include "game/system/RaceConfig.hh"
#include "game/system/RaceManager.hh"
#include "game/ui/page/RacePage.hh"

#include <sp/settings/Settings.hh>

// Read by KartBody.S, KartObject.S and KartSub.S: 0x4e draws a kart solid, 0x3 see-through.
extern "C" u8 s_playerDrawPriorities[12];
u8 s_playerDrawPriorities[12];

namespace Kart {

enum class SoundSetting {
    None,
    Partial,
    Full,
};

static u32 WatchedPlayerId() {
    auto *racePage = UI::RacePage::Instance();
    return racePage ? racePage->watchedPlayerId() : 0;
}

static bool PlayerIsSolid(u32 playerId) {
    auto &raceScenario = System::RaceConfig::Instance()->raceScenario();
    if (raceScenario.players[playerId].type != System::RaceConfig::Player::Type::Ghost) {
        return true;
    }

    switch (Settings::getSetting<Settings::Setting::TASolidGhosts>()) {
    case Settings::TASolidGhosts::None:
        return false;
    case Settings::TASolidGhosts::All:
        return true;
    default:
        return playerId == WatchedPlayerId();
    }
}

static SoundSetting GetGhostSoundSetting(u32 playerId) {
    bool isWatched = playerId == WatchedPlayerId();

    switch (Settings::getSetting<Settings::Setting::TAGhostSound>()) {
    case Settings::TAGhostSound::None:
        return SoundSetting::None;
    case Settings::TAGhostSound::All:
        return isWatched ? SoundSetting::Full : SoundSetting::Partial;
    default:
        return isWatched ? SoundSetting::Full : SoundSetting::None;
    }
}

void KartObjectManager::beforeCalc() {
    for (u32 i = 0; i < m_count; i++) {
        s_playerDrawPriorities[i] = PlayerIsSolid(i) ? 0x4e : 0x3;
    }

    auto *raceManager = System::RaceManager::Instance();
    auto *effectManager = Effect::EffectManager::Instance();
    auto &raceScenario = System::RaceConfig::Instance()->raceScenario();
    for (u32 i = 0; i < m_count; i++) {
        if (raceScenario.players[i].type != System::RaceConfig::Player::Type::Ghost) {
            continue;
        }

        auto soundSetting = GetGhostSoundSetting(i);
        auto *kartSound = m_objects[i]->getKartSound();
        auto *driver = m_objects[i]->getDriver();
        bool hasFinished = raceManager && raceManager->player(i)->hasFinished();

        if (kartSound) {
            kartSound->m_isLocal = soundSetting == SoundSetting::Full;
            kartSound->m_isGhost = soundSetting == SoundSetting::None;
        }
        if (driver && driver->sound) {
            driver->sound->isLocal = soundSetting == SoundSetting::Full && !hasFinished;
            driver->sound->isGhost = soundSetting == SoundSetting::None || hasFinished;
        }

        if (effectManager) {
            if (auto *effect = effectManager->getKartEffect(i)) {
                effect->m_isGhost = i != WatchedPlayerId();
            }
        }
    }
}

extern "C" void KartObjectManager_beforeCalc(KartObjectManager *self) {
    self->beforeCalc();
}

} // namespace Kart
