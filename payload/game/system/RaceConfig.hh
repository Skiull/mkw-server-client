#pragma once

#include <Common.hh>

#include "game/system/Mii.hh"
#include "game/util/Registry.hh"

#include <array>

// Place-holder.
inline constexpr u8 g_playerIdToReplay = 0;
inline constexpr u8 g_localPlayerIdToReplay = 0;

namespace System {

/// Configuration for the current race.
///
/// For configuration over a set of VS/BT races, see GlobalContext / SectionParams.
class RaceConfig {
public:
    RaceConfig();
    virtual ~RaceConfig();
    virtual void dt(s32 type);

    // The game's own enums, shared with mkw-server's race verification (Registry).
    using EngineClass = Registry::EngineClass;
    using GameMode = Registry::GameMode;

    struct Player {
        using Type = Registry::PlayerType;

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
        u8 _dc[0xde - 0xdc];
        u16 rankIconId;
        u8 rank;
        u8 startingSpot;
        u8 _e2[0xe4 - 0xe2];
        u32 rating;
        u8 _e8[0xf0 - 0xe8];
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

        bool isOnline() const;
        bool isOnlineVS() const;
        bool isOnlineBattle() const;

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
        u32 seed1;
        u32 seed2;
        u8 _b7c[0xbec - 0xb7c];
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

    // Sets up mkw-server replays from the replay file.
    void initReplay();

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
