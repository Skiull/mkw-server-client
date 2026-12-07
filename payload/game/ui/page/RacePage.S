#include <Common.S>

// Allow pausing during the countdown in offline singleplayer modes, except Time Trials.
//
// RacePage::onPause (vf_70) lets the pause through at once while the race is running:
//     +0x68  cmpwi r0, 2      // r0 = RaceManager::m_state, 2 = Racing
//     +0x6c  beq   +0xbc      // pause allowed
// Any other state (the countdown included) falls through to +0x70, whose checks refuse the pause.
// We take over the beq: for a mode that may pause during the countdown we jump to +0x90 instead,
// which skips only those refusing checks (the "race is over" and "page refuses" checks after them
// stay in place, like in mkw-sp's unconditional version of this patch).
//
// RacePage_isCountdownPauseAllowed() decides which modes (see RacePage.cc). r3 is s_raceManager
// here and +0x90 needs it, so it is kept across the call.
PATCH_B_START(RacePage_onPause, 0x6c)
    beq .LonPause_racing // Original instruction

    stwu r1, -0x10 (r1)
    mflr r0
    stw r0, 0x14 (r1)
    stw r3, 0x8 (r1)

    bl RacePage_isCountdownPauseAllowed
    cmpwi r3, 0x0

    lwz r3, 0x8 (r1)
    lwz r0, 0x14 (r1)
    mtlr r0
    addi r1, r1, 0x10

    beq .LonPause_vanilla
    b RacePage_onPause + 0x90

.LonPause_vanilla:
    b RacePage_onPause + 0x70 // Original fall-through

.LonPause_racing:
    b RacePage_onPause + 0xbc
PATCH_B_END(RacePage_onPause, 0x6c)



// Ghost replay (from mkw-sp). Everything below only changes the ghost replay section (0x34),
// except the name balloon count, which only changes in Time Trials (see RacePage.cc).

PATCH_B_START(RacePage_initInputs, 0x240)
    // Check if the section id is ghost replay
    cmpwi r0, 0x34
    bne .LinitInputs_end

    li r0, 0x6a // Pretend it's live view instead, to switch between the racers

.LinitInputs_end:
    cmpwi r0, 0x6a // Original instruction
    b RacePage_initInputs + 0x244
PATCH_B_END(RacePage_initInputs, 0x240)

// One name balloon per ghost (up to 11) in Time Trials
PATCH_BL_START(RacePage_initControls, 0x5cc)
    b RacePage_getNameBalloonCount
PATCH_BL_END(RacePage_initControls, 0x5cc)

PATCH_BL_START(RacePage_initControls, 0x680)
    b RacePage_getNameBalloonCount
PATCH_BL_END(RacePage_initControls, 0x680)

PATCH_B_START(RacePage_beforeCalc, 0x3c)
    // Check if the section id is ghost replay
    cmpwi r0, 0x34
    bne .LbeforeCalc_end

    // Check that the countdown has started
    lis r4, s_raceManager@ha
    lwz r4, s_raceManager@l (r4)
    lwz r4, 0x28 (r4)
    cmpwi r4, 0x0
    beq .LbeforeCalc_end

    li r0, 0x6a // If the section is ghost replay, pretend it's live view instead

.LbeforeCalc_end:
    cmpwi r0, 0x6a // Original instruction
    b RacePage_beforeCalc + 0x40
PATCH_B_END(RacePage_beforeCalc, 0x3c)

// Wait until the end of the race in ghost replay, not just until the watched ghost finishes
PATCH_B_START(RacePage_canChangeSection, 0x14)
    bne .LcanChangeSection_no // Original instruction (inverted)

    lis r4, s_sectionManager@ha
    lwz r4, s_sectionManager@l (r4)
    lwz r4, 0x0 (r4)
    lwz r4, 0x0 (r4)
    cmpwi r4, 0x34
    beq .LcanChangeSection_no

    b RacePage_canChangeSection + 0x20

.LcanChangeSection_no:
    b RacePage_canChangeSection + 0x18
PATCH_B_END(RacePage_canChangeSection, 0x14)

PATCH_REPLACE_START(RacePage_canReplace, 0xd4)
    b 0x1c // Only reached in the ghost replay sections
PATCH_REPLACE_END(RacePage_canReplace, 0xd4)

// Also hide the HUD when pausing a ghost replay
PATCH_B_START(RacePage_onPause, 0x138)
    lis r3, s_sectionManager@ha
    lwz r3, s_sectionManager@l (r3)
    lwz r3, 0x0 (r3)
    lwz r3, 0x0 (r3)
    cmpwi r3, 0x34
    beq .LonPause_hideHud

    lis r3, s_raceConfig@ha // Original instruction
    b RacePage_onPause + 0x13c

.LonPause_hideHud:
    b RacePage_onPause + 0x174
PATCH_B_END(RacePage_onPause, 0x138)
