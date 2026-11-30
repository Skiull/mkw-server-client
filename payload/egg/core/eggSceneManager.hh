#pragma once

#include "egg/core/eggScene.hh"

namespace EGG {

class ColorFader;

class SceneManager {
public:
    enum AfterFadeType {
        StatusIdle = -1,
        StatusChangeScene = 0,
        StatusChangeSiblingScene = 1,
        StatusOutgoing = 2,
        StatusReinitialize = 3,
        StatusIncoming = 4,
    };

    void changeSiblingScene(int sceneId);
    void reinitCurrentScene();

    // 1-frame fade, then destroy+create the same scene (safe SceneManager path).
    bool changeSiblingSceneAfterFadeOut(int sceneId);

    void REPLACED(createScene)(s32 sceneId, Scene *parent);
    void REPLACE createScene(s32 sceneId, Scene *parent);

    Scene *currentScene() const {
        return m_currScene;
    }

    ColorFader *colorFader() const {
        return m_fader;
    }

    AfterFadeType transitionStatus() const {
        return m_transitionStatus;
    }

private:
    u8 _00[0x04 - 0x00];

protected:
    void *m_creator;

private:
    u8 _08[0x0c - 0x08];
    Scene *m_currScene;               // +0x0c
    u8 _10[0x14 - 0x10];
    s32 m_nextSceneId;                // +0x14
    u8 _18[0x20 - 0x18];
    AfterFadeType m_transitionStatus; // +0x20
    ColorFader *m_fader;            // +0x24
    u32 _28;
};
static_assert(sizeof(SceneManager) == 0x2c);

} // namespace EGG
