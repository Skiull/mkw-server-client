#include "RacePage.hh"

#include "game/item/PowManager.hh"
#include "game/kart/KartObjectManager.hh"
#include "game/kart/KartState.hh"
#include "game/system/RaceConfig.hh"
#include "game/system/RaceManager.hh"
#include "game/ui/ctrl/CtrlRaceBattleAddPoint.hh"
#include "game/ui/ctrl/CtrlRaceBattlePoint.hh"
#include "game/ui/ctrl/CtrlRaceBattleTotalPoint.hh"
#include "game/ui/ctrl/CtrlRaceInputDisplay.hh"
#include "game/ui/ctrl/CtrlRaceLap.hh"
#include "game/ui/ctrl/CtrlRacePing.hh"
#include "game/ui/ctrl/CtrlRaceSegmentTimer.hh"
#include "game/ui/ctrl/CtrlRaceSpeed.hh"

#include <sp/SegmentTimer.hh>
#include <sp/net/mkw_server/MKWServer.hh>
#include <sp/TimeTrialCheats.hh>
#include <sp/settings/Settings.hh>

extern "C" {
#include <revolution/kpad.h>
#include <revolution/pad.h>
#include <revolution/wpad.h>
}

#include <sp/net/mkw_server/RoomManager.hh>
#include "game/ui/SectionManager.hh"

namespace UI {

namespace Control {

enum {
    Time = 1 << 1,
    Count = 1 << 2,
    Map = 1 << 3,
    RankNum = 1 << 4,
    Lap = 1 << 5,
    ItemWindow = 1 << 6,
    Point = 1 << 7,
    GhostTimeDiff = 1 << 8,
    Live = 1 << 9,
    Score = 1 << 10,
    ItemBalloon = 1 << 11,
    GhostMessage = 1 << 12,
};

} // namespace Control

// Offline battles show the race results pages (free-for-all or teams) instead of the vanilla
// red/blue battle results.
PageId RacePage::getReplacement() {
    switch (id()) {
    case PageId::Bt1pHud:
    case PageId::Bt2pHud:
    case PageId::Bt3pHud:
    case PageId::Bt4pHud:
        if (System::RaceConfig::Instance()->isOfflineBattle()) {
            return PageId::ResultRaceUpdate;
        }
        [[fallthrough]];
    default:
        return REPLACED(getReplacement)();
    }
}

bool RacePage::pingEnabled() const {
    return Settings::getSetting<Settings::Setting::Ping>() == Settings::Ping::Enabled &&
            MKWServer::hasMKWServerAddress();
}

static u32 localPlayerCount() {
    u32 count = System::RaceConfig::Instance()->raceScenario().localPlayerCount;
    return count < 1 ? 1 : count;
}

// The speedometer is left out in 3-4 player battles (no room next to the score).
static bool hasSpeedometer(u32 controls) {
    return localPlayerCount() <= 2 || !(controls & Control::Point);
}

// Vanilla passes the return into initChildren().
u8 RacePage::getControlCount(u32 controls) const {
    u8 count = REPLACED(getControlCount)(controls);

    auto *raceConfig = System::RaceConfig::Instance();
    if ((controls & Control::Point) && raceConfig->isOfflineBattle()) {
        // Free-for-all battles have no team total (the vanilla count includes one).
        if (raceConfig->raceScenario().spMaxTeamSize < 2) {
            count--;
        }
    }

    if (pingEnabled()) {
        count++;
    }

    // From mkw-sp: the lap counters are ours (they move for the speedometer) but vanilla
    // already counts them.
    if (hasSpeedometer(controls)) {
        count += localPlayerCount(); // CtrlRaceSpeed
    }
    // Like mkw-sp: no input display control when Vanilla Mode is on.
    if (!Settings::IsVanillaModeEnabled()) {
        count += localPlayerCount(); // CtrlRaceInputDisplay
    }

    if (SP::SegmentTimerAllowed()) {
        count++; // CtrlRaceSegmentTimer
    }

    // Vanilla counts getNameBalloonCount() name balloons; RacePage.S creates nameBalloonCount().
    count += nameBalloonCount() - getNameBalloonCount();

    return count;
}

u32 RacePage::nameBalloonCount() const {
    u32 count = getNameBalloonCount();
    auto gameMode = System::RaceConfig::Instance()->raceScenario().gameMode;
    if (count != 0 && gameMode == System::RaceConfig::GameMode::TimeAttack) {
        return 12;
    }
    return count;
}

void RacePage::onInit() {
    REPLACED(onInit)();

    m_lastWatchedPlayerId = m_watchedPlayerId;
}

// This gets called right after initChildren(). We can hook it to load our controls. Vanilla
// fills the children from the start, ours go at the end.
void RacePage::initControls(u32 controls) {
    // Offline battles get the release's battle HUD; online battle keeps the vanilla one.
    auto *raceConfig = System::RaceConfig::Instance();
    u32 battleControls = raceConfig->isOfflineBattle() ? controls & Control::Point : 0;
    REPLACED(initControls)(controls & ~(Control::Lap | battleControls));

    u32 index = getControlCount(controls) - 1;
    u32 localCount = localPlayerCount();
    auto &raceScenario = raceConfig->raceScenario();

    if (pingEnabled()) {
        auto *control = new CtrlRacePing;
        insertChild(index--, control, 0);
        control->load();
    }

    if (controls & Control::Lap) {
        for (u32 i = 0; i < localCount; i++) {
            auto *control = new CtrlRaceLap;
            insertChild(index--, control, 0);
            control->load(localCount, i);
        }
    }

    // Battle score HUD (balloons popped / coins collected), from the release.
    if (battleControls) {
        u32 screenCount = localCount == 3 ? 4 : localCount;
        for (u32 i = 0; i < localCount; i++) {
            auto *control = new UI::CtrlRaceBattlePoint;
            insertChild(index--, control, 0);
            char variant[0x20];
            snprintf(variant, std::size(variant), "CtrlRacePoint_%u_%u", screenCount, i);
            control->loadSP(variant, i);
        }
        for (u32 i = 0; i < localCount; i++) {
            auto *control = new UI::CtrlRaceBattleAddPoint;
            insertChild(index--, control, 0);
            char variant[0x20];
            snprintf(variant, std::size(variant), "BattleAddPoint_%u_%u", screenCount, i);
            control->loadSP(variant, i);
        }
        if (raceScenario.spMaxTeamSize >= 2) {
            auto *control = new UI::CtrlRaceBattleTotalPoint;
            insertChild(index--, control, 0);
            control->load();
        }
    }

    if (hasSpeedometer(controls)) {
        for (u32 i = 0; i < localCount; i++) {
            auto *control = new CtrlRaceSpeed;
            insertChild(index--, control, 0);
            control->load(localCount, i);
        }
    }

    if (!Settings::IsVanillaModeEnabled()) {
        for (u32 i = 0; i < localCount; i++) {
            auto *control = new CtrlRaceInputDisplay;
            insertChild(index--, control, 0);
            control->load(localCount, i);
        }
    }

    if (SP::SegmentTimerAllowed()) {
        auto *control = new CtrlRaceSegmentTimer;
        insertChild(index--, control, 0);
        control->load();
    }
}

// Hop dodge practice feedback, after the henrymkw/mkw-sp fork: a POW Block hits when its timer
// reaches 45, and hopping on that frame dodges it. The first hop between 55 and 35 is timed.
namespace HopDodge {

enum {
    WindowStart = 55,
    HitFrame = 45,
    WindowEnd = 35,
    ShowFrames = 150, // How long the result stays on screen
};

static bool s_inWindow = false;
static bool s_timed = false;
static bool s_hopButtonHeld = false;
static u32 s_showTimer = 0;

// The drift/hop button of player 0's controller.
static bool HopButtonPressed() {
    auto *raceManager = System::RaceManager::Instance();
    if (!raceManager) {
        return false;
    }
    auto *padProxy = raceManager->player(0)->padProxy();
    u16 buttons = padProxy->currentRaceInputState().rawButtons;
    switch (padProxy->pad()->getControllerId()) {
    case Registry::Controller::WiiWheel:
    case Registry::Controller::WiiRemoteAndNunchuck:
        return buttons & 0x0400; // Wii Remote B (WPAD_BUTTON_B)
    case Registry::Controller::Classic:
        return buttons & (KPAD_CL_BUTTON_B | KPAD_CL_TRIGGER_R);
    case Registry::Controller::GameCube:
        return buttons & (PAD_BUTTON_B | PAD_TRIGGER_R);
    default:
        return false;
    }
}

} // namespace HopDodge

namespace ReplayQuit {

static u32 s_heldFrames = 0;
static bool s_quitting = false;

// + on a Wii Remote or Classic Controller, or Start on a GameCube controller, read straight
// from the hardware: a watcher has no kart, so no race input.
static bool QuitButtonHeld() {
    WPADCLStatus status{};
    KPADGetUnifiedWpadStatus(0, &status, 1);
    if (*reinterpret_cast<u16 *>(&status) & 0x0010 /* WPAD_BUTTON_PLUS */) {
        return true;
    }
    u32 type;
    if (WPADProbe(0, &type) == 0 && type == 2 /* Classic */ && (status.buttons & WPAD_CL_BUTTON_PLUS)) {
        return true;
    }
    PADStatus gc[4]{};
    PADRead(gc);
    return (gc[0].buttons & PAD_BUTTON_START);
}

} // namespace ReplayQuit
// The position tracker (CtrlRaceRankNum) in Practice and ghost replays, if the Position Tracker
// setting is on and there is another racer. Offline VS has it already.
static u32 positionTrackerControl() {
    if (!SP::IsOfflineTimeTrial() ||
            System::RaceConfig::Instance()->raceScenario().playerCount <= 1) {
        return 0;
    }
    bool allowed = Settings::getSetting<Settings::Setting::PositionTracker>() ==
            Settings::PositionTracker::All;
    return allowed ? Control::RankNum : 0;
}

u32 TARacePage::getControls() const {
    return REPLACED(getControls)() | positionTrackerControl();
}

u32 GhostReplayRacePage::getControls() const {
    u32 controls = 0;
    controls |= Control::Time;
    controls |= Control::Count;
    controls |= Control::Map;
    controls |= positionTrackerControl();
    controls |= Control::Lap;
    controls |= Control::ItemWindow;
    return controls;
}

void RacePage::afterCalc() {
    m_lastWatchedPlayerId = m_watchedPlayerId;

    REPLACED(afterCalc)();
    SP::SegmentTimer::Calc();
    calcHopDodgeFeedback();
}



void RacePage::calcHopDodgeFeedback() {
    using namespace HopDodge;

    auto *powManager = Item::PowManager::Instance();
    auto *kartObjectManager = Kart::KartObjectManager::Instance();
    if (!m_ghostMessage || !powManager || !kartObjectManager || !SP::HopDodgePracticeAllowed()) {
        return;
    }

    bool buttonHeld = HopButtonPressed();
    bool buttonPressed = buttonHeld && !s_hopButtonHeld;
    s_hopButtonHeld = buttonHeld;

    u32 timer = powManager->powTimer();
    bool inWindow = timer <= WindowStart && timer >= WindowEnd;
    if (inWindow && !s_inWindow) {
        s_timed = false;
    }

    s32 result = 0;
    bool hasResult = false;
    if (inWindow && !s_timed) {
        // Early hops show up as a hop start; late ones may not (the POW already hit), so the
        // button counts too.
        auto *state = kartObjectManager->object(0)->m_accessor.state;
        if (state->hopStart() || buttonPressed) {
            s_timed = true;
            hasResult = true;
            result = static_cast<s32>(timer) - HitFrame; // > 0: early, < 0: late
        }
    } else if (!inWindow && s_inWindow && !s_timed) {
        s_timed = true;
        hasResult = true;
        result = INT32_MIN; // No hop
    }
    s_inWindow = inWindow;

    if (hasResult) {
        MessageInfo info{};
        u32 messageId;
        if (result == INT32_MIN) {
            messageId = 10161;
        } else if (result == 0) {
            messageId = 10158;
        } else if (result > 0) {
            messageId = 10159;
            info.intVals[0] = result;
        } else {
            messageId = 10160;
            info.intVals[0] = -result;
        }
        m_ghostMessage->setMessageAll(messageId, &info);
        m_ghostMessage->setVisible(true);
        s_showTimer = ShowFrames;
    } else if (s_showTimer > 0 && --s_showTimer == 0) {
        m_ghostMessage->setVisible(false);
    }
}

// Watching a replay: hold + (Start on GameCube) for a second to leave. The server closes the
// replay room once its only real player has left.
void CalcReplayQuit() {
    using namespace ReplayQuit;
    if (!MKWServer::s_watchReplay) {
        s_heldFrames = 0;
        s_quitting = false;
        return;
    }
    if (s_quitting) {
        return;
    }
    bool held = QuitButtonHeld();
    if (held && s_heldFrames == 0) {
        SP_LOG("Replay: quit button down");
    }
    s_heldFrames = held ? s_heldFrames + 1 : 0;
    if (s_heldFrames < 60) {
        return;
    }
    s_quitting = true;
    SP_LOG("Replay: quit by the watcher");
    MKWServer::s_watchReplay = false;
    MKWServer::sendLeaveRoomRequest();
    auto *sectionManager = SectionManager::Instance();
    auto players = sectionManager->getLocalPlayerCount();
    sectionManager->setNextSection(players > 1 ? SectionId::WifiMulti : SectionId::WifiSingle, 1);
    sectionManager->startChangeSection(0, 0xff);
}

} // namespace UI

extern "C" u32 RacePage_getNameBalloonCount(const UI::RacePage *page) {
    return page->nameBalloonCount();
}

// Pausing during the countdown (RacePage.S): every offline singleplayer mode but Time Trials, so
// VS, Battle and Practice (the TimeAttack game mode outside of a vanilla Time Trial session).
// Online races, and Time Trials, keep the game's own behaviour.
extern "C" bool RacePage_isCountdownPauseAllowed() {
    auto *raceConfig = System::RaceConfig::Instance();
    if (raceConfig == nullptr) {
        return false;
    }
    auto &scenario = raceConfig->raceScenario();
    for (u32 i = 0; i < 12; i++) {
        if (scenario.players[i].type == System::RaceConfig::Player::Type::Online) {
            return false;
        }
    }

    using GameMode = System::RaceConfig::GameMode;
    switch (scenario.gameMode) {
    case GameMode::OfflineVS:
    case GameMode::OfflineBT:
        return true;
    case GameMode::TimeAttack:
        return !SP::IsVanillaTimeTrialSession();
    default:
        return false;
    }
}
