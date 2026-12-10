#include <Common.S>

// Ghost saving in TimeAttackSplitsPage::beforeInAnim: save the ghost of every finished Time
// Trial to the SD card, not only new best times (mkw-sp does the same), but never in Practice.
// The best time, flap and ranking handling is left as it is.

// A new best time sets SectionParams+0x3d0 ("save the ghost") when the ghost recorder
// (InputManager+0xec) is not full (+0x14 != 3) and the time is under 6 minutes. Any other time
// clears it at +0x300 (stb r0, 0x3d0(r3) with r0 = 0). Use the same conditions there instead.
// r3 is the section params, r29 the page, r0 and r4 are reloaded right after.
PATCH_B_START(TimeAttackSplitsPage_beforeInAnim, 0x300)
    li r0, 0x0

    lis r4, s_inputManager@ha
    lwz r4, s_inputManager@l (r4)
    lwz r4, 0xec (r4)
    lwz r4, 0x14 (r4)
    cmpwi r4, 0x3
    beq 1f

    lhz r4, 0x1ac (r29) // Finish time minutes
    cmplwi r4, 0x6
    bge 1f

    li r0, 0x1
1:
    stb r0, 0x3d0 (r3)
    b TimeAttackSplitsPage_beforeInAnim + 0x304
PATCH_B_END(TimeAttackSplitsPage_beforeInAnim, 0x300)

// The flag is read at +0x580 to build and save the ghost and show "Ghost data saved". Only
// Single Player → Time Trials saves ghosts: never Practice, and never after a practice tool
// (that save would be dropped anyway). r4 is reloaded or unused after this.
PATCH_B_START(TimeAttackSplitsPage_beforeInAnim, 0x580)
    lbz r0, 0x3d0 (r3) // Original instruction

    lis r4, SP_vanillaTimeTrialSession@ha
    lbz r4, SP_vanillaTimeTrialSession@l (r4)
    cmpwi r4, 0x0
    beq 1f

    lis r4, TimeTrialCheats_practiceUsed@ha
    lbz r4, TimeTrialCheats_practiceUsed@l (r4)
    cmpwi r4, 0x0
    beq 2f
1:
    li r0, 0x0
2:
    b TimeAttackSplitsPage_beforeInAnim + 0x584
PATCH_B_END(TimeAttackSplitsPage_beforeInAnim, 0x580)
