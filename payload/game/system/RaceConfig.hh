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

        u8 _00[0x04 - 0x00];
        u8 spTeam; // Team in battles (was unused padding)
        s8 screenId;
        s8 ghostProxyId;
        u8 _07[0x08 - 0x07];
        u32 vehicleId;
        u32 characterId;
        Type type;
        u8 _14[0xcc - 0x14];
        u32 team; // Vanilla: 0 red, 1 blue, 2 none
        Registry::Controller controllerId;
        u8 _d4[0xd8 - 0xd4];
        u16 prevScore;
        u16 score;
        u8 _dc[0xe0 - 0xdc];
        u8 rank;
        u8 _e1[0xf0 - 0xe1];
    };
    static_assert(sizeof(Player) == 0xf0);
    static_assert(offsetof(Player, team) == 0xcc);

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
        s8 screenPlayerIds[4];
        u8 _b68[0xb70 - 0xb68];
        union {
            u32 modeFlags; // 1: mirror, 2: teams, 4: competition
            struct {
                // Team size in battles, 0 or 1 is free-for-all. Unused bits that vanilla copies
                // from the menu scenario to the race scenario (same bits as mkw-sp).
                u32 spMaxTeamSize : 3;
                u32 : 1;
                u32 draw : 3; // Number of teams tied with the winning team (battle team results)
                u32 : 25;
            };
        };
        u8 _b74[0xbec - 0xb74];
        u8 (*ghostBuffer)[11][0x2800]; // Raw ghost files (RKG), up to 11 ghosts
    };
    static_assert(sizeof(Scenario) == 0xbf0);
    static_assert(offsetof(Scenario, battleType) == 0xb58);
    static_assert(offsetof(Scenario, modeFlags) == 0xb70);

    Scenario &raceScenario();
    Scenario &menuScenario();
    Scenario &awardsScenario() {
        return m_awardsScenario;
    }
    // Offline battles have no vanilla (red/blue) teams: free-for-all or our own teams (spTeam).
    void REPLACED(initRace)();
    REPLACE void initRace();
    // Whether two players are on the same team (always false when there are no teams).
    bool isSameTeam(u32 p0, u32 p1) const;
    // The battle port only runs in offline battles; online battle (mkw-server) stays vanilla.
    bool isOfflineBattle() const {
        return m_raceScenario.gameMode == GameMode::OfflineBT;
    }
    // The awards after an offline battle (the awards race itself has its own game mode).
    bool isOfflineBattleAwards() const {
        return m_menuScenario.gameMode == GameMode::OfflineBT ||
                m_awardsScenario.gameMode == GameMode::OfflineBT;
    }
    u8 (&ghostBuffers())[2][11][0x2800];
    void applyEngineClass();
    // Fill Local/CPU/None player slots for offline VS/BT before character select / race.
    void applyPlayers();

    REPLACE static RaceConfig *CreateInstance();
    static RaceConfig *Instance();

private:
    static void REPLACED(ConfigurePlayers)(Scenario &scenario, u32 screenCount);
    REPLACE static void ConfigurePlayers(Scenario &scenario, u32 screenCount);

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
