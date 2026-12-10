#pragma once

#include <Common.hh>

#include "game/ui/page/PageId.hh"

namespace UI {

// Only the hooked functions (the vtables stay vanilla).

class ResultRaceUpdatePage {
public:
    PageId REPLACED(getReplacement)();
    REPLACE PageId getReplacement();
};

class ResultRaceTotalPage {
public:
    PageId REPLACED(getReplacement)();
    REPLACE PageId getReplacement();
};

} // namespace UI
