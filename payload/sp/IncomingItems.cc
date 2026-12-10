#include "IncomingItems.hh"

#include "game/item/ItemDirector.hh"
#include "game/item/ItemInventory.hh"
#include "game/kart/KartMove.hh"
#include "game/kart/KartObjectManager.hh"
#include "game/kart/VehiclePhysics.hh"
#include "game/system/RaceManager.hh"

#include <sp/TimeTrialCheats.hh>

#include <common/TVec3.hh>

#include <cstddef>

extern "C" {
// PAL 0x807BC908 — stocks item id + quantity on an ItemInventory (ported via symbols.txt).
void Item_setStockItemAndAmount(Item::ItemInventory *inventory, s32 itemId, s32 qty);
}

namespace SP {

namespace {

// SeekyCt ItemBehaviour (0x1C). useFunction at +0x18.
struct ItemBehaviour {
    u8 _00[0x18];
    void (*useFunction)(void *kartItem);
};
static_assert(sizeof(ItemBehaviour) == 0x1c);

// itemBehaviourTable base addresses (Call Item Function's ItemFuncs is table+0x18).
ItemBehaviour *BehaviourTable() {
    switch (*reinterpret_cast<const char *>(0x80000003)) {
    case 'P':
        return reinterpret_cast<ItemBehaviour *>(0x809c36a0);
    case 'E':
        return reinterpret_cast<ItemBehaviour *>(0x809bee98);
    case 'J':
        return reinterpret_cast<ItemBehaviour *>(0x809c2700);
    case 'K':
        return reinterpret_cast<ItemBehaviour *>(0x809b1ce0);
    default:
        return nullptr;
    }
}

constexpr u32 COOLDOWN_MIN = 150;
constexpr u32 COOLDOWN_SPAN = 120;
constexpr f32 AHEAD_DIST = 2200.0f;

const Item::ItemId kCycle[] = {
        Item::ItemId::Nana,
        Item::ItemId::FIB,
        Item::ItemId::Bomb,
};

u32 NextCooldown(u32 seed) {
    return COOLDOWN_MIN + (seed % (COOLDOWN_SPAN + 1));
}

Item::ItemInventory *InventoryOf(Kart::KartItem *kartItem) {
    return reinterpret_cast<Item::ItemInventory *>(reinterpret_cast<u8 *>(kartItem) + 0x88);
}

} // namespace

u32 IncomingItems::s_cooldown = COOLDOWN_MIN;
u32 IncomingItems::s_nextIndex = 0;

void IncomingItems::Reset() {
    s_cooldown = COOLDOWN_MIN;
    s_nextIndex = 0;
}

void IncomingItems::Calc() {
    if (!IncomingItemsAllowed()) {
        return;
    }

    auto *raceManager = System::RaceManager::Instance();
    if (!raceManager || raceManager->state() != System::RaceManager::RaceState::Racing) {
        return;
    }
    if (raceManager->player(0) && raceManager->player(0)->hasFinished()) {
        return;
    }

    if (s_cooldown > 0) {
        s_cooldown--;
        return;
    }

    TrySpawn();
    s_cooldown = NextCooldown(s_nextIndex * 97u + s_cooldown);
}

void IncomingItems::TrySpawn() {
    DropAtAhead(static_cast<u32>(kCycle[s_nextIndex % std::size(kCycle)]));
    s_nextIndex++;
    MarkPracticeUsed();
}

void IncomingItems::DropAtAhead(u32 itemKind) {
    auto *itemDirector = Item::ItemDirector::Instance();
    auto *kartObjectManager = Kart::KartObjectManager::Instance();
    auto *table = BehaviourTable();
    if (!itemDirector || !kartObjectManager || !table || itemKind >= 19) {
        return;
    }

    Kart::KartItem *kartItem = itemDirector->getKartItem();
    Kart::KartObject *object = kartObjectManager->object(0);
    if (!kartItem || !object) {
        return;
    }

    auto *useFn = table[itemKind].useFunction;
    if (!useFn) {
        s_cooldown = 30;
        return;
    }

    Kart::VehiclePhysics *physics = object->getVehiclePhysics();
    Kart::KartMove *move = object->getKartMove();
    if (!physics || !move) {
        return;
    }

    Vec3 saved = physics->pos();
    const Vec3 *dir = move->internalVelDir();
    f32 len = Vec3::Norm(*dir);
    if (len >= 0.001f) {
        f32 inv = 1.0f / len;
        Vec3 unit{dir->x * inv, dir->y * inv, dir->z * inv};
        physics->pos() = saved + unit * AHEAD_DIST;
    }

    Item_setStockItemAndAmount(InventoryOf(kartItem), static_cast<s32>(itemKind), 1);
    useFn(kartItem);

    physics->pos() = saved;
}

} // namespace SP
