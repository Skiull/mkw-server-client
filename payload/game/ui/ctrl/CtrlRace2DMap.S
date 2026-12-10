// See LICENSE-mkw-sp

#include <Common.S>

PATCH_B_START(CtrlRace2DMapCharacter_calcTransform, 0x138)
    // Check if the section id is ghost replay
    cmpwi r0, 0x34
    bne .Lend

    li r0, 0x6a // Pretend it's live view instead, to highlight the watched racer

.Lend:
    cmpwi r0, 0x6a // Original instruction

    b CtrlRace2DMapCharacter_calcTransform + 0x13c
PATCH_B_END(CtrlRace2DMapCharacter_calcTransform, 0x138)
