#pragma once

#include "game/ui/page/Page.hh"

namespace UI {

class RacePage : public Page {
public:
    ~RacePage() override;

    static TypeInfo *GetTypeInfo();
    static RacePage *Instance() {
        return s_instance;
    }

    u32 watchedPlayerId() const {
        return m_watchedPlayerId;
    }

    // The watched racer of the last frame (the camera follows a newly watched racer 1 frame late).
    u32 lastWatchedPlayerId() const {
        return m_lastWatchedPlayerId;
    }

    // Called from RacePage.S: in Time Trials, 12 name balloons when the page has any, so every
    // ghost can have a tag (from mkw-sp).
    u32 nameBalloonCount() const;

    PageId REPLACED(getReplacement)();
    REPLACE PageId getReplacement() override;

    void REPLACED(onInit)();
    REPLACE void onInit() override;

protected:
    virtual void vf_64() = 0;
    virtual u32 getControls() const = 0;
    virtual u32 getNameBalloonCount() const;
    virtual void vf_70();
    virtual void vf_74();
    virtual void vf_78();
    virtual void vf_7c();

    void REPLACED(afterCalc)();
    REPLACE void afterCalc() override;

private:
    u8 REPLACED(getControlCount)(u32 controls) const;
    REPLACE u8 getControlCount(u32 controls) const;
    void REPLACED(initControls)(u32 controls);
    REPLACE void initControls(u32 controls);

    bool pingEnabled() const;

    // Hop dodge practice: early/late feedback in the "ghost data cannot be saved" box.
    void calcHopDodgeFeedback();

    PageId m_replacement;
    u8 _048[0x05c - 0x048];
    LayoutUIControl *m_ghostMessage; // Only in Time Trials
    u8 _060[0x064 - 0x060];
    u32 m_watchedPlayerId;
    u8 _068[0x069 - 0x068];
    u8 m_lastWatchedPlayerId; // Added (was padding)
    u8 _06a[0x1dc - 0x06a];

    static RacePage *s_instance;
};
static_assert(sizeof(RacePage) == 0x1dc);

// Watching a replay: hold + (Start on GameCube) to leave. Called every frame.
void CalcReplayQuit();
// The Time Trials HUD page. Practice and ghost races get the position tracker if it is enabled.
class TARacePage : public RacePage {
public:
    TARacePage();
    ~TARacePage() override;

protected:
    u32 REPLACED(getControls)() const;
    REPLACE u32 getControls() const override;
};

class GhostReplayRacePage : public RacePage {
public:
    GhostReplayRacePage();
    ~GhostReplayRacePage() override;

protected:
    // Like mkw-sp: the Time Trial HUD (time, lap, map, item window...) instead of the vanilla
    // replay one. Our controls (speedometer, input display) are added by initControls.
    REPLACE u32 getControls() const override;
};

} // namespace UI

// Called from RacePage.S: may the race be paused during the countdown?
extern "C" bool RacePage_isCountdownPauseAllowed();
extern "C" u32 RacePage_getNameBalloonCount(const UI::RacePage *page);
