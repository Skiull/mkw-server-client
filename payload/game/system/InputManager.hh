#pragma once

#include <Common.hh>

extern "C" {
#include <revolution.h>
}

#include "game/util/Registry.hh"

namespace System {

namespace Button {

enum {
    Accel = 1 << 0,
    Brake = 1 << 1,
    Item = 1 << 2,
    Drift = 1 << 3,
    BrakeDrift = 1 << 4, // Added
    LookBackwards = 1 << 5,
};

} // namespace Button

namespace Trick {

enum {
    Off,
    Up,
    Down,
    Left,
    Right,
};

} // namespace Trick

namespace RaceInput {

enum {
    Up = 1 << 0,
    Down = 1 << 1,
    Left = 1 << 2,
    Right = 1 << 3,
    Accel = 1 << 4,
    Drift = 1 << 5,
    Brake = 1 << 6,
    Item = 1 << 7,
};

} // namespace RaceInput
struct RaceInputState {
    RaceInputState();
    virtual ~RaceInputState();
    virtual void dt(s32 type);

    static void SetStickX(RaceInputState &state, u8 stickX);
    static void SetStickY(RaceInputState &state, u8 stickY);
    static void SetTrick(RaceInputState &state, u8 trick);

    bool isInputValid() const;

    // Bits 0  -  6: See RaceInput
    // Bits 8  - 11: rawStick.x
    // Bits 12 - 15: rawStick.y
    u16 inputBitfield() const;

    u16 _04 : 10;
    bool lookBackwards : 1;
    bool brakeDrift : 1;
    bool drift : 1;
    bool item : 1;
    bool brake : 1;
    bool accelerate : 1;
    u16 rawButtons;
    Vec2<f32> stick;
    Vec2<u8> rawStick;
    u8 trick;
    u8 rawTrick;
    bool isValid : 1;
};
static_assert(sizeof(RaceInputState) == 0x18);

struct UIInputState {
    u8 _00[0x08 - 0x00];
    Vec2<f32> stick;
    u8 _10[0x34 - 0x10];
};
static_assert(sizeof(UIInputState) == 0x34);

class Pad {
public:
    Pad();
    virtual ~Pad();
    virtual void dt(s32 type);

protected:
    virtual void process(RaceInputState &raceInputState, UIInputState &uiInputState) = 0;

public:
    virtual Registry::Controller getControllerId() const;
    virtual void vf_14();
    virtual void vf_18();
    virtual void vf_1c();
    virtual void vf_20();
    virtual void vf_24();
    virtual void vf_28();
    virtual void vf_2c();
    virtual void vf_30();
    virtual void vf_34();
    virtual void vf_38();
    virtual void vf_3c();
    virtual void vf_40();
    virtual void vf_44();

protected:
    void processSimplified(RaceInputState &raceInputState, bool isPressed);

public:
    void calc();

private:
    RaceInputState m_currentRaceInputState;
    UIInputState m_currentUIInputState;
    u8 _50[0x90 - 0x50];
};
static_assert(sizeof(Pad) == 0x90);

class PlayerPad : public Pad {
public:
    PlayerPad();
    ~PlayerPad() override;

private:
    u8 _90[0xa8 - 0x90];
};
static_assert(sizeof(PlayerPad) == 0xa8);

class WiiPad : public Pad {
public:
    WiiPad();
    ~WiiPad() override;

private:
    u8 _920[0x920 - 0x90];
};
static_assert(sizeof(WiiPad) == 0x920);

class GCPad : public Pad {
public:
    GCPad();
    ~GCPad() override;

private:
    u8 _90[0xb0 - 0x90];
};
static_assert(sizeof(GCPad) == 0xb0);

class PadProxy {
public:
    PadProxy();
    virtual ~PadProxy();
    virtual void dt(s32 type);
    virtual void calc(bool isPaused);
    virtual void reset();
    virtual void setRaceInputState(const RaceInputState &inputState);
    virtual void vf_18();
    virtual void vf_1c();
    virtual void vf_20();

    void setInputStateFromReplayFile(u16 time);

    void setDriftType(Registry::DriftType driftType);

    const RaceInputState &currentRaceInputState() const;
    Pad *pad() const;
    void setPad(Pad *pad, Pad *r5);

    Registry::DriftType driftType() const {
        return m_driftType;
    }

private:
    Pad *m_pad;
    Pad *m_uiPad;
    Pad *m_playerPad;
    u8 _10[0x28 - 0x10];
    RaceInputState m_currentRaceInputState;
    RaceInputState m_lastRaceInputState;
    u8 _58[0xc0 - 0x58];
    Registry::DriftType m_driftType : 16;
    u8 _c2[0xd8 - 0xc2];
};
static_assert(sizeof(PadProxy) == 0xd8);

class DummyPad : public Pad {
public:
    DummyPad();
    ~DummyPad() override;

protected:
    void process(RaceInputState &raceInputState, UIInputState &uiInputState) override;
};

class GhostPad : public Pad {
public:
    GhostPad();
    ~GhostPad() override;

protected:
    void process(RaceInputState &raceInputState, UIInputState &uiInputState) override;

private:
    u8 _90[0xa8 - 0x90];
};
static_assert(sizeof(GhostPad) == 0xa8);

class GhostPadProxy : public PadProxy {
public:
    GhostPadProxy();
    ~GhostPadProxy() override;

    void setPad(GhostPad *pad, const void *inputs, bool driftIsAuto);
    void init();
    void start();
    void end();

private:
    u8 _d8[0xe4 - 0xd8];
    bool m_isLocked;
    u8 _e5[0xec - 0xe5];
};
static_assert(sizeof(GhostPadProxy) == 0xec);

class PlayerPadProxy : public PadProxy {
public:
    PlayerPadProxy();
    ~PlayerPadProxy() override;
    void dt(s32 type) override;
    void calc(bool isPaused) override;
    void reset() override;
    void vf_18() override;
    void vf_1c() override;

private:
    u8 _d8[0xe4 - 0xd8];
    bool m_isLocked;
    u8 _e5[0xec - 0xe5];
};
static_assert(sizeof(PlayerPadProxy) == 0xec);

// Like mkw-sp: the game only has 4 ghost pads (shared with the local players), and always reads
// the first ghost file. Every ghost gets its own pad and proxy (indexed by player id) instead,
// so several ghosts can be raced or watched at once.
class InputManager {
public:
    // for mkw-server replays, not vanilla offline.
    void setLocalPlayerDriftType(Registry::DriftType driftType);

    PlayerPadProxy *playerProxy(u32 i);
    GhostPadProxy *extraGhostProxy(u32 i);

    void setGhostPad(u32 i, const void *ghostInputs, bool driftIsAuto);

    void REPLACED(reset)();
    REPLACE void reset();
    void REPLACED(calcPads)(bool isPaused);
    REPLACE void calcPads(bool isPaused);
    void REPLACED(calc)();
    REPLACE void calc();
    void REPLACED(initGhostProxies)();
    REPLACE void initGhostProxies();
    void REPLACED(startGhostProxies)();
    REPLACE void startGhostProxies();
    void endExtraGhostProxy(u32 playerId);
    void REPLACED(endGhostProxies)();
    REPLACE void endGhostProxies();

    static REPLACE InputManager *CreateInstance();
    static InputManager *Instance();

private:
    InputManager();

    u8 _0000[0x0004 - 0x0000];
    PlayerPadProxy m_playerProxies[4];
    GhostPadProxy m_ghostProxies[4];
    u8 _0764[0x1690 - 0x0764];
    DummyPad m_dummyPad;
    u8 m_wiiPads[4][0x920]; // WiiPad[4]
    u8 m_gcPads[4][0xb0]; // GCPad[4]
    u8 _3e60[0x4154 - 0x3e60];
    bool m_isPaused;
    u8 _4155[0x415c - 0x4155];
    GhostPad *m_extraGhostPads;         // Added
    GhostPadProxy *m_extraGhostProxies; // Added

    static InputManager *s_instance;
};
static_assert(sizeof(InputManager) == 0x415c + sizeof(void *) * 2);

} // namespace System
