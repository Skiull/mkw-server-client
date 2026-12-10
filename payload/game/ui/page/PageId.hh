// See LICENSE-mkw-sp

#pragma once

namespace UI {

enum class PageId {
    None = -0x1,
    Empty = 0x0,

    Bt1pHud = 0x12,
    Bt2pHud = 0x13,
    Bt3pHud = 0x14,
    Bt4pHud = 0x15,
    AfterVsMenu = 0x22,
    AfterBtMenu = 0x23,
    AfterBtFinal = 0x24,
    ResultRaceUpdate = 0x2F,
    ResultRaceTotal = 0x30,
    ResultTeamVSTotal = 0x32,
    ResultBattleUpdate = 0x33,
    ResultBattleTotal = 0x34,
    AwardInterface = 0x3C,
    WifiRaceEndCountDown = 0x45,
    WifiRaceEndWait = 0x48,

    RaceConfirm = 0x4B,
    YesNoPopup = 0x4E,

    Title = 0x57,
    Model = 0x5C,
    PlayerPad = 0x61,

    SingleTop = 0x69,
    CharacterSelect = 0x6B,
    // 0x6A = GpClassSelect (unused — SingleTop has no Grand Prix)

    VehicleSelect = 0x6C,
    DriftSelect = 0x6D,
    CourseSelect = 0x6E, // Replaces RaceCupSelect
    // Disabled {
    RaceCourseSelect = 0x6F,
    // }
    TimeAttackTop = 0x70,
    TimeAttackGhostList = 0x71,
    VSSelect = 0x72, // Solo Race / Team Race
    VSSetting = 0x73,
    BattleModeSelect = 0x75,
    BattleSetting = 0x77,
    // Disabled {
    BattleCupSelect = 0x78,
    BattleCourseSelect = 0x79,
    // }
    MultiTop = 0x80,
    MultiDriftSelect = 0x82,

    WifiShutdown = 0x87,
    WifiMenuTop = 0x8B,
    WifiMenuModeSelect = 0x8C,
    WifiFriendMenu = 0x8D,
    WifiRandomMatching = 0x8F,

    GhostManager = 0xA7,

    Max = 0xD3,

    ExtensionsBegin = 0xff,

    MenuSettings,
    MenuLeaderboard,
    MenuReplayList,
    PackSelect,

    ExtensionsEnd,
};
static_assert(
        static_cast<size_t>(PageId::ExtensionsEnd) > static_cast<size_t>(PageId::ExtensionsBegin));

constexpr size_t StandardPageCount() {
    return static_cast<size_t>(PageId::Max);
}

constexpr size_t ExtendedPageCount() {
    return static_cast<size_t>(PageId::ExtensionsEnd) -
            static_cast<size_t>(PageId::ExtensionsBegin);
}

} // namespace UI