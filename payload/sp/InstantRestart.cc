#include "InstantRestart.hh"

namespace SP {

// Instant Restart is disabled for now — GameScene::reinit and same-scene sibling reload
// both crashed (ISI / missing RecognizePadWindow.brctr). Stub kept so call sites compile.

bool InstantRestartKeepSaveState() {
    return false;
}

void InstantRestartBegin() {}

void InstantRestartEnd() {}

void SoftRestartRace() {}

void ProcessInstantRestartInput(bool /* isPressed */, bool /* holdToTrigger */) {}

} // namespace SP
