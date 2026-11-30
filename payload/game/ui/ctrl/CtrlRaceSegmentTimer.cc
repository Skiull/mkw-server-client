#include "CtrlRaceSegmentTimer.hh"

#include "game/ui/Font.hh"

#include <sp/SegmentTimer.hh>
#include <sp/TimeTrialCheats.hh>
#include <sp/settings/Settings.hh>

namespace UI {

CtrlRaceSegmentTimer::CtrlRaceSegmentTimer() = default;

CtrlRaceSegmentTimer::~CtrlRaceSegmentTimer() = default;

void CtrlRaceSegmentTimer::calcSelf() {
    process();

    if (!SP::SegmentTimerAllowed()) {
        setVisible(false);
        return;
    }

    auto mode = Settings::getSetting<Settings::Setting::SegmentTimer>();
    bool show = false;
    if (mode == Settings::SegmentTimer::Live) {
        // Live stays on screen after freeze until the next savestate load.
        show = SP::SegmentTimer::IsRunning() || SP::SegmentTimer::HasResult();
    } else if (mode == Settings::SegmentTimer::ResultOnly) {
        show = SP::SegmentTimer::ShouldFlashResult();
    }

    setVisible(show);
    if (!show) {
        return;
    }

    u32 min = 0, sec = 0, ms = 0;
    SP::SegmentTimer::FormatTime(SP::SegmentTimer::ElapsedFrames(), min, sec, ms);
    // Obliterate live HUD: "Segment S.mmm" (total seconds, not M:SS).
    u32 totalSec = min * 60u + sec;

    MessageInfo info{};
    info.intVals[0] = static_cast<s32>(totalSec);
    info.intVals[1] = static_cast<s32>(ms);
    setMessage("text", 10192, &info);
}

void CtrlRaceSegmentTimer::load() {
    m_localPlayerId = 0;
    LayoutUIControl::load("game_image", "segment_timer", "SegmentTimer_1_0", nullptr);
}

} // namespace UI
