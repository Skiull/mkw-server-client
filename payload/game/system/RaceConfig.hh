#pragma once

#include <Common.hh>

#include "game/util/Registry.hh"

namespace System {

/// Configuration for the current race.
///
/// For configuration over a set of VS/BT races, see GlobalContext / SectionParams.
class RaceConfig {
public:
    RaceConfig();
    virtual ~RaceConfig();
    virtual void dt(s32 type);

    enum class EngineClass {
        CC50 = 0,
        CC100 = 1,
        CC150 = 2,
    };

    enum class GameMode {
        OfflineVS = 1,
        TimeAttack = 2,
        OfflineBT = 3,
        Mission = 4,
        OnlinePrivateVS = 7,
        OnlinePrivateBT = 10,
        Awards = 11,
    };

    struct Player {
        enum class Type {
            Local = 0,
            CPU = 1,
            Ghost = 3,
            Online = 4,
            None = 5,
        };

        u8 _00[0x05 - 0x00];
        s8 screenId;
        s8 ghostProxyId;
        u8 _07[0x08 - 0x07];
        u32 vehicleId;
        u32 characterId;
        Type type;
        u8 _14[0xf0 - 0x14];
    };
    static_assert(sizeof(Player) == 0xf0);

    struct Scenario {
        bool isVs() const {
            switch (gameMode) {
            case GameMode::OfflineVS:
            case GameMode::TimeAttack:
                return true;
            default:
                return false;
            }
        }

        bool isBattle() const {
            switch (gameMode) {
            case GameMode::OfflineBT:
                return true;
            default:
                return false;
            }
        }

        bool mirror() const {
            return modeFlags & 1;
        }

        u8 _000[0x004 - 0x000];
        u8 playerCount;
        u8 screenCount;
        u8 localPlayerCount;
        u8 _007[0x008 - 0x007];
        Player players[12];
        Registry::Course courseId;
        EngineClass engineClass;
        GameMode gameMode;
        u32 cameraMode;
        u32 battleType; // 0 balloon, 1 coin
        u32 cpuMode;
        u32 itemMode;
        u8 _b64[0xb70 - 0xb64];
        u32 modeFlags; // 1: mirror, 2: teams, 4: competition
        u8 _b74[0xbec - 0xb74];
        u8 (*ghostBuffer)[11][0x2800]; // Raw ghost files (RKG), up to 11 ghosts
    };
    static_assert(sizeof(Scenario) == 0xbf0);
    static_assert(offsetof(Scenario, battleType) == 0xb58);

    Scenario &raceScenario();
    Scenario &menuScenario();
    u8 (&ghostBuffers())[2][11][0x2800];
    void applyEngineClass();
    // Fill Local/CPU/None player slots for offline VS/BT before character select / race.
    void applyPlayers();

    REPLACE static RaceConfig *CreateInstance();
    static RaceConfig *Instance();

private:
    u8 _0004[0x0020 - 0x0004];

public:
    Scenario m_raceScenario;
    Scenario m_menuScenario;
    Scenario m_awardsScenario;
    u8 m_ghostBuffers[2][11][0x2800];

    static RaceConfig *s_instance;
};

extern "C" void RaceConfigScenario_resetGhostPlayerTypes(RaceConfig::Scenario *self);


} // namespace System
