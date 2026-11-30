#include "eggSceneManager.hh"

#include "game/system/ResourceManager.hh"

extern "C" {
#include "egg/core/eggColorFader.h"
}

namespace EGG {

void SceneManager::createScene(s32 sceneId, Scene *parent) {
    System::ResourceManager::OnCreateScene(static_cast<System::SceneId>(sceneId));
    REPLACED(createScene)(sceneId, parent);
}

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
