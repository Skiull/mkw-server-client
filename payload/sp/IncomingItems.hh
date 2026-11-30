#pragma once

#include <Common.hh>

namespace SP {

// Offline TT practice: spawn bananas / FIBs / bombs ahead on the player's line
// (obliterate-style "ghost ahead backing you" MVP — no shells yet).
class IncomingItems {
public:
    static void Calc();
    static void Reset();

private:
    static void TrySpawn();
    static void DropAtAhead(u32 itemKind);

    static u32 s_cooldown;
    static u32 s_nextIndex;
};

} // namespace SP
