// See LICENSE-mkw-sp

#include <Common.S>

// Ghost replays load the character voices like a normal race, and treat ghosts like local
// players (their sound is then picked by the TAGhostSound setting, see KartObjectManager.cc).

PATCH_BL_START(Snd_80716170, 0x10)
    lwz r3, 0x10 (r3) // Original instruction, get section id

    // Check that the section id is ghost replay
    cmpwi r3, 0x34
    bnelr

    // Enable the loading of character voices
    li r3, 0x3
    b Snd_80716170 + 0x18
PATCH_BL_END(Snd_80716170, 0x10)

PATCH_REPLACE_START(Snd_80716170, 0xa0)
    nop // Remove ghost player type check
PATCH_REPLACE_END(Snd_80716170, 0xa0)

PATCH_BL_START(Snd_80716170, 0xd0)
    cmpwi r3, 0x0 // Original instruction, check if the player is local
    bnelr // If that's the case we are done

    // Otherwise check if the player is a ghost
    mr r3, r28
    bl KartObjectProxy_isGhost

    cmpwi r3, 0x0 // Original instruction again
    b Snd_80716170 + 0xd4
PATCH_BL_END(Snd_80716170, 0xd0)

PATCH_B_START(Snd_80719044, 0xd0)
    // Ghosts count as local players here, so some screens have no player: rank them last instead
    // of reading through a null pointer. cr0 is still needed at +0xdc.
    li r12, 0xff
    cmplwi cr1, r0, 0x2c
    bgt cr1, .Lsnd_80719044_store
    lwzx r3, r3, r0 // Original instruction
    cmpwi cr1, r3, 0x0
    beq cr1, .Lsnd_80719044_store
    lbz r12, 0x20 (r3)
.Lsnd_80719044_store:
    mr r0, r12
    b Snd_80719044 + 0xd8
PATCH_B_END(Snd_80719044, 0xd0)
