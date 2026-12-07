#pragma once

#include <Common.hh>

// Also read by the ghost save patch in TimeAttackSplitsPage.S.
extern "C" u8 SP_vanillaTimeTrialSession;

namespace SP {

// Set when entering Single Player → Time Trials (not Practice). Forces vanilla TT behavior
// for the session until Practice or another mode is chosen.
inline bool &VanillaTimeTrialSession() {
    return reinterpret_cast<bool &>(SP_vanillaTimeTrialSession);
}

inline void SetVanillaTimeTrialSession(bool locked) {
    VanillaTimeTrialSession() = locked;
}

inline bool IsVanillaTimeTrialSession() {
    return VanillaTimeTrialSession();
}

// In a Time Trial ghost replay (watching a ghost, player 0 is a ghost). Like mkw-sp, replays use
// the settings page values even in a vanilla Time Trials session.
bool IsGhostReplay();

} // namespace SP
