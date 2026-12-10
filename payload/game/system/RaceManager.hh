#pragma once

#include <Common.hh>

#include "game/system/InputManager.hh"
#include "game/system/MapdataKartPoint.hh"

namespace System {

class RaceManager {
public:
    enum class RaceState {
        IntroCamera = 0,
        Countdown = 1,
        Racing = 2,
        Finishing = 3,
        Finished = 4,
    };

    class Player {
    public:
        const PadProxy *padProxy() const {
            return m_padProxy;
        }

        u8 maxLap() const {
            return m_maxLap;
        }

        u8 rank() const {
            return m_rank;
        }

        // Points scored in battles (balloons popped or coins collected).
        u16 battleScore() const {
            return m_battleScore;
        }

        bool hasFinished() const {
            return m_hasFinished;
        }

        // Race% including laps (decomp RaceManagerPlayer::raceCompletion at +0x0C).
        f32 raceCompletion() const {
            return *reinterpret_cast<const f32 *>(reinterpret_cast<const u8 *>(this) + 0x0C);
        }

        void setExtraGhostPadProxy();

    private:
        REPLACE void calc();
        void REPLACED(calc)();

        u8 _00[0x08 - 0x00];
        u8 m_playerId;
        u8 _09[0x20 - 0x09];
        u8 m_rank;
        u8 _21[0x22 - 0x21];
        u16 m_battleScore;
        u8 _24[0x26 - 0x24];
        u8 m_maxLap;
        u8 _27[0x38 - 0x27];
        u32 _pad0 : 30;
        bool m_hasFinished : 1;
        u32 _pad1 : 1;
        u8 _3c[0x48 - 0x3c];
        PadProxy *m_padProxy;
        u8 _4c[0x54 - 0x4c];
    };
    static_assert(sizeof(Player) == 0x54);

    const Player *player(u32 playerId) const {
        return m_players[playerId];
    }

    u16 introTimer() const {
        return m_introTimer;
    }

    u32 countdownTimer() const {
        return m_countdownTimer;
    }

    bool hasCountdownStarted() const {
        return m_canCountdownStart;
    }

    void startCountdown() {
        m_canCountdownStart = true;
    }

    RaceState state() const {
        return m_state;
    }

    static u8 GetLapCount();
    RaceState raceState() const {
        return m_state;
    }

    bool isRaceOngoing() const {
        switch (m_state) {
        case RaceState::Countdown:
        case RaceState::Racing:
        case RaceState::Finishing:
            return true;
        default:
            return false;
        }
    }

    static RaceManager *Instance() {
        return s_instance;
    }

    static RaceManager *REPLACED(CreateInstance)();
    static REPLACE RaceManager *CreateInstance();

private:
    // 0x805331b4
    // Hooked to update countdown begin and set inputs for replays.
    REPLACE void update();
    void REPLACED(update)();

    // Passes the packets received on the current frame from the replay file to
    // NetManager::processRacePacket() to be imported.
    void updateReplay();

    void REPLACED(endPlayerRace)(u32 playerId);
    REPLACE void endPlayerRace(u32 playerId);

    // Offline battles: free-for-all or our teams (spTeam) instead of the vanilla red/blue start
    // points (from mkw-sp).
    MapdataKartPoint *REPLACED(getKartPoint)(u32 playerId);
    REPLACE MapdataKartPoint *getKartPoint(u32 playerId);
    void REPLACED(getStartTransform)(Vec3 *pos, Vec3 *rot, u32 playerId);
    REPLACE void getStartTransform(Vec3 *pos, Vec3 *rot, u32 playerId);

    u8 _00[0x0c - 0x00];
    Player **m_players;
    u8 _10[0x1c - 0x10];
    u8 m_finishedPlayerCount;
    u8 m_disconnectedPlayerCount;

    // Begins counting down when loaded into race, stops when countdown begins
    u16 m_introTimer;

    // Begins counting when race countdown starts
    u32 m_countdownTimer;
    u8 m_battleKartPointStart;
    u8 _25[0x28 - 0x25];
    RaceState m_state;
    bool m_introWasSkipped;
    bool m_spectatorMode;
    bool m_canCountdownStart;
    bool m_cutSceneMode;
    bool m_lapCountingIsEnabled;
    u8 _31[0x4c - 0x31];

    static RaceManager *s_instance;
};
static_assert(sizeof(RaceManager) == 0x4c);

} // namespace System
