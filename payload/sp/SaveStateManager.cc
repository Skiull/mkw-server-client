#include "SaveStateManager.hh"

extern "C" {
#include "revolution.h"
}
#include <tuple>

#include "game/item/ItemDirector.hh"

#include "sp/SegmentTimer.hh"
#include "sp/TimeTrialCheats.hh"

namespace SP {

SaveStateManager *SaveStateManager::s_instance = nullptr;
std::optional<Kart::KartSaveState> SaveStateManager::s_persisted = std::nullopt;

void SaveStateManager::CreateInstance() {
    if (s_instance) {
        return;
    }

    s_instance = new SaveStateManager;
    s_instance->restorePersisted();
}

void SaveStateManager::DestroyInstance() {
    if (!s_instance) {
        return;
    }

    delete s_instance;
    s_instance = nullptr;
}

void SaveStateManager::persistForInstantRestart() {
    if (m_kartSaveState.has_value()) {
        s_persisted = m_kartSaveState;
    } else {
        s_persisted.reset();
    }
}

void SaveStateManager::restorePersisted() {
    if (s_persisted.has_value()) {
        m_kartSaveState = s_persisted;
        s_persisted.reset();
    }
}

auto SaveStateManager::GetKartState() {
    auto kartObjectManager = Kart::KartObjectManager::Instance();
    auto kartObject = kartObjectManager->object(0);
    auto physics = kartObject->getVehiclePhysics();

    auto item = Item::ItemDirector::Instance()->getKartItem();

    return std::make_tuple(kartObject->m_accessor, physics, item);
}

void SaveStateManager::save() {
    if (!SaveStatesAllowed()) {
        return;
    }
    auto [accessor, physics, item] = GetKartState();
    m_kartSaveState.emplace(accessor, physics, item);
}

void SaveStateManager::reload() {
    if (!SaveStatesAllowed()) {
        return;
    }
    if (m_kartSaveState.has_value()) {
        auto [accessor, physics, item] = GetKartState();
        (*m_kartSaveState).reload(accessor, physics, item);
        MarkPracticeUsed();
        SegmentTimer::OnSavestateLoad();
    } else {
        SP_LOG("SaveStateManager: Reload requested without save!");
    }
}

void SaveStateManager::processInput(bool isPressed) {
    if (!isPressed) {
        if (m_framesHeld == 0) {
            return;
        }

        if (m_framesHeld <= 30 && m_kartSaveState.has_value()) {
            SP_LOG("Reloading!");
            reload();
        } else {
            SP_LOG("Saving!");
            save();
        }

        m_framesHeld = 0;
    } else if (m_framesHeld != 255) {
        m_framesHeld++;
    }
}

} // namespace SP
