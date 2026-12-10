#pragma once

#include "game/ui/MiiGroup.hh"
#include "game/util/Registry.hh"

#include <Common.hh>

namespace UI {

struct Player {
    u8 _0[0x8 - 0x0];
    u8 rankIconId;
    u8 _9[0xc - 0x9];
};
static_assert(sizeof(Player) == 0xc);

class SectionParams {
public:
    u8 getLocalPlayerCount() const;
    void copyPlayerMiis();
    void clearCourses() {}

    u8 getRankIconId(u8 localPlayerId) const {
        return m_players[localPlayerId].rankIconId;
    }

    u8 _000[0x124 - 0x000];
    u32 m_localPlayerCount;
    u8 _128[0x12c - 0x128];
    Registry::Character m_localCharacterIds[4];
    Registry::Vehicle m_localVehicleIds[4];
    u32 m_raceCourseId;
    u32 m_battleCourseId;
    u8 _154[0x164 - 0x154];
    u32 m_driftModes[4];
    u8 _174[0x188 - 0x174];
    MiiGroup m_playerMiis;
    Player m_players[2];
    MiiGroup m_localPlayerMiis;
    u8 _2d0[0x3c4 - 0x2d0];
    u32 m_timeAttackGhostType;
    Registry::Course m_timeAttackCourseId;
    s32 m_timeAttackLicenseId;
    u8 _3d0[0x510 - 0x3d0];
    // SP-added
    u32 m_timeAttackGhostCount;
    u32 m_timeAttackGhostIndices[11];
};
static_assert(offsetof(SectionParams, m_localPlayerCount) == 0x124);
static_assert(offsetof(SectionParams, m_timeAttackGhostType) == 0x3c4);
static_assert(offsetof(SectionParams, m_timeAttackGhostCount) == 0x510);

} // namespace UI