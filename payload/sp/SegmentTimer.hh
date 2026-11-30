#pragma once

#include "common/TVec3.hh"

namespace SP {

// Practice segment timer (obliterate-style): each savestate load starts a timer; it stops at the
// finish line or at a pause-menu Segment End. Gated by SegmentTimer setting + offline TT.
class SegmentTimer {
public:
    static void OnSavestateLoad();
    static void Calc(); // Call once per frame from RacePage

    static void SetSegmentEndFromPlayer();
    static void ClearSegmentEnd();
    static bool HasSegmentEnd();

    // Display helpers (frames at ~60fps).
    static bool IsRunning();
    static bool HasResult();
    // ResultOnly: true only while the result flash window is open.
    static bool ShouldFlashResult();
    static u32 ElapsedFrames();
    static void FormatTime(u32 frames, u32 &outMin, u32 &outSec, u32 &outMs);

private:
    static void Stop();
    static bool CrossingSegmentEnd();

    static bool s_running;
    static bool s_hasResult;
    static u32 s_frames;
    static u32 s_resultShowFrames;
    static bool s_hasEnd;
    static Vec3 s_endPos;
    static f32 s_endCompletion;
};

} // namespace SP
