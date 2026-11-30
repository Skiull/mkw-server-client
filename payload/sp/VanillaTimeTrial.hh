#pragma once

namespace SP {

// Set when entering Single Player → Time Trials (not Practice). Forces vanilla TT behavior
// for the session until Practice or another mode is chosen.
inline bool &VanillaTimeTrialSession() {
    static bool locked = false;
    return locked;
}

inline void SetVanillaTimeTrialSession(bool locked) {
    VanillaTimeTrialSession() = locked;
}

inline bool IsVanillaTimeTrialSession() {
    return VanillaTimeTrialSession();
}

} // namespace SP
