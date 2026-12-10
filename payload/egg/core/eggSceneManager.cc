#include "eggSceneManager.hh"

#include "game/system/ResourceManager.hh"
#include "game/system/RootScene.hh"

#include <egg/core/eggSystem.hh>

extern "C" {
#include "egg/core/eggColorFader.h"
#include "revolution/mem/expHeap.h"

#include <revolution.h>
}

namespace EGG {

// The game scene (menu or race) being created or running, if any. Other scenes (e.g. the SP fatal
// scene) aren't System::Scene.
static System::Scene *s_gameScene = nullptr;
static bool s_creatingGameScene = false;

static MEMHeapHandle HandleOf(Heap *heap) {
    if (!heap) {
        return nullptr;
    }
    return *reinterpret_cast<MEMHeapHandle *>(reinterpret_cast<u8 *>(heap) + 0x10);
}

static void LogHeap(const char *name, Heap *heap) {
    u32 totalSize, freeSize, largestFree;
    MEMExGetExpHeapStats(HandleOf(heap), &totalSize, &freeSize, &largestFree);
    SP_LOG("  %s: size 0x%x, free 0x%x, largest 0x%x", name, totalSize, freeSize, largestFree);
}

static void LogHeaps(const char *when, s32 sceneId) {
    SP_LOG("%s scene %d", when, sceneId);
    if (auto *rootScene = System::RootScene::Instance()) {
        LogHeap("root mem1", rootScene->m_heapCollection.mem1);
        LogHeap("root mem2", rootScene->m_heapCollection.mem2);
    }
    if (s_gameScene) {
        LogHeap("scene mem1", s_gameScene->m_heapCollection.mem1);
        LogHeap("scene mem2", s_gameScene->m_heapCollection.mem2);
    }
}

void SceneManager::createScene(s32 sceneId, Scene *parent) {
    auto id = static_cast<System::SceneId>(sceneId);
    bool isGameScene = id == System::SceneId::Menu || id == System::SceneId::Race;
    s_gameScene = nullptr;
    if (isGameScene) {
        LogHeaps("Creating", sceneId);
    }

    System::ResourceManager::OnCreateScene(id);
    s_creatingGameScene = isGameScene;
    REPLACED(createScene)(sceneId, parent);
    s_creatingGameScene = false;

    if (isGameScene) {
        s_gameScene = static_cast<System::Scene *>(m_currScene);
        LogHeaps("Created", sceneId);
    }
}

} // namespace EGG

extern "C" const char *SP_DescribeHeap(const void *handle) {
    if (auto *rootScene = System::RootScene::Instance()) {
        if (handle == EGG::HandleOf(rootScene->m_heapCollection.mem1)) {
            return "root scene mem1";
        }
        if (handle == EGG::HandleOf(rootScene->m_heapCollection.mem2)) {
            return "root scene mem2";
        }
    }
    auto *scene = EGG::s_gameScene;
    if (!scene && EGG::s_creatingGameScene) {
        if (auto *sceneManager = EGG::TSystem::Instance().getSceneManager()) {
            scene = static_cast<System::Scene *>(sceneManager->currentScene());
        }
    }
    if (scene) {
        if (handle == EGG::HandleOf(scene->m_heapCollection.mem1)) {
            return "game scene mem1";
        }
        if (handle == EGG::HandleOf(scene->m_heapCollection.mem2)) {
            return "game scene mem2";
        }
    }
    return "other";
}

namespace EGG {

bool SceneManager::changeSiblingSceneAfterFadeOut(int sceneId) {
    if (m_transitionStatus != StatusIdle) {
        return false;
    }
    if (!m_fader) {
        return false;
    }

    // ColorFader::mFrameCount at +0x0A (default 20).
    *reinterpret_cast<u16 *>(reinterpret_cast<u8 *>(m_fader) + 0x0A) = 1;

    if (!EGG_ColorFader_fadeOut(reinterpret_cast<EGG_ColorFader *>(m_fader))) {
        return false;
    }

    m_nextSceneId = sceneId;
    m_transitionStatus = StatusChangeSiblingScene;
    return true;
}

} // namespace EGG
