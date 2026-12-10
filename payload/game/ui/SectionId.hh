// See LICENSE-mkw-sp

#pragma once

namespace UI {

enum class SectionId {
    None = -1,

    VSDemo = 0x1A,
    BTDemo = 0x1B,

    TA = 0x1F,
    VS1P = 0x20,
    VS2P = 0x21,
    VS3P = 0x22,
    VS4P = 0x23,
    TeamVS1P = 0x24,
    TeamVS2P = 0x25,
    TeamVS3P = 0x26,
    TeamVS4P = 0x27,
    Battle1P = 0x28,
    Battle2P = 0x29,
    Battle3P = 0x2A,
    Battle4P = 0x2B,
    TAReplay = 0x2F,
    GhostTA = 0x30,
    GhostTAOnline = 0x31,
    GhostReplayChannel = 0x32,
    GhostReplayDownload = 0x33,
    GhostReplay = 0x34,
    AwardsGP = 0x35,
    AwardsVS = 0x36,
    AwardsBT = 0x38,

    TitleFromMenu = 0x41,

    Single = 0x48,
    SingleChangeDriver = 0x49,
    SingleChangeCourse = 0x4A,
    SingleSelectVSCourse = 0x4B,
    SingleSelectBTCourse = 0x4C,
    SingleChangeMission = 0x4D,
    SingleChangeGhostData = 0x4E,

    Multi = 0x54,

    WifiSingle = 0x55,
    WifiSingleDC = 0x56,
    WifiSingleFriend = 0x57,

    WifiMulti = 0x5b,
    WifiMultiDC = 0x5c,
    WifiMultiFriend = 0x5d,

    WifiSingleVSGameplay = 0x68,

    Max = 0x95,
};

} // namespace UI