#pragma once

#include "game/system/MapdataKartPoint.hh"

namespace System {

// The course's KMP data. Only what the battle start points need (see RaceManager.cc).
class CourseMap {
public:
    const MapdataKartPointAccessor *kartPoint() const {
        return m_kartPoint;
    }

    static CourseMap *Instance() {
        return s_instance;
    }

private:
    u8 _00[0x08 - 0x00];
    MapdataKartPointAccessor *m_kartPoint;
    u8 _0c[0x54 - 0x0c];

    static CourseMap *s_instance;
};
static_assert(sizeof(CourseMap) == 0x54);

} // namespace System
