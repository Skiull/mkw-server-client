#pragma once

#include <Common.hh>

namespace SP {

// Sorts ids[0, count) so that before(ids[i], ids[j]) never holds for i > j, keeping the order of
// equal ids. Much smaller than std::sort, for the few ids (players, teams) it is used on.
template <typename F>
void InsertionSort(u32 *ids, u32 count, F before) {
    for (u32 i = 1; i < count; i++) {
        u32 id = ids[i];
        u32 j = i;
        for (; j > 0 && before(id, ids[j - 1]); j--) {
            ids[j] = ids[j - 1];
        }
        ids[j] = id;
    }
}

} // namespace SP
