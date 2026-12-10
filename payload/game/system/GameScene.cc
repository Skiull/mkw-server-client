#include "GameScene.hh"

#include "game/ui/page/RacePage.hh"

#include "sp/FastMenus.hh"
#include "sp/TestCheats.hh"
#include "sp/net/OpenHost.hh"
#include "sp/net/mkw_server/GameHash.hh"
#include "sp/settings/Settings.hh"

u32 g_frameCount = 0;

// Read by game/system/Deflicker.S.
extern "C" u8 Deflicker_disabled;
u8 Deflicker_disabled = 0;

namespace System {

bool GameScene::s_isPaused = false;

void GameScene::calc() {
    g_frameCount++;
    Deflicker_disabled = Settings::getSetting<Settings::Setting::NoDeflicker>() ==
            Settings::NoDeflicker::Enabled;
    SP::TestCheats::RunFrame();
    MKWServer::GameHash::Calc();
    SP::OpenHost::Calc();
    UI::CalcReplayQuit();
    SP::FastMenus::Calc();
    REPLACED(calc)();
    // The game refreshes m_isPaused inside calc (before deciding whether to run calcSubsystems).
    s_isPaused = m_isPaused;
}

// FPS Mode setting (from mkw-sp).
void GameScene::setFramerate(bool is30FPS) {
    switch (Settings::getSetting<Settings::Setting::FPSMode>()) {
    case Settings::FPSMode::Force60:
        return REPLACED(setFramerate)(false);
    case Settings::FPSMode::Force30:
        return REPLACED(setFramerate)(true);
    default:
        return REPLACED(setFramerate)(is30FPS);
    }
}

} // namespace System
