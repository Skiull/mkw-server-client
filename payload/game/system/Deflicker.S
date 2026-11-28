#include <Common.S>

// Remove Deflicker (setting NoDeflicker): mkw-sp's eggDisplay.S, as posted on
// mariokartwii.com ("Disable Deflicker Filter [MKW-SP Team]", C2 code at PAL 0x8021A028).
// Turns off the copy filter when the video mode is progressive. Only while the flag is set.
PATCH_B_START(EGG_Display_copyFilterHook, 0x0)
    cntlzw r0, r3 // Original instruction
    lis r12, Deflicker_disabled@ha
    lbz r12, Deflicker_disabled@l(r12)
    cmpwi r12, 0x0
    beq 1f
    lwz r5, 0x14(r5)
    cmpwi r5, 0x0
    bnelr
    li r0, 0x0
1:
    b EGG_Display_copyFilterHook + 0x4
PATCH_B_END(EGG_Display_copyFilterHook, 0x0)
