#include "TeamColors.hh"

namespace UI::TeamColors {

GXColor Get(u32 teamId) {
    // Normal palette (this tree has no colour-blind setting).
    GXColor colors[12] = {
            {255, 0, 0, 255},
            {0, 170, 255, 255},
            {0, 255, 0, 255},
            {255, 255, 0, 255},
            {255, 0, 255, 255},
            {255, 255, 255, 255},
            {213, 94, 0, 255},
            {0, 114, 178, 255},
            {0, 158, 115, 255},
            {240, 228, 66, 255},
            {204, 121, 167, 255},
            {255, 255, 255, 255},
    };
    return colors[teamId];
}

} // namespace UI::TeamColors