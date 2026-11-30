#pragma once

namespace SP {

// Instant Restart is stubbed out (crashed on soft-reinit / scene reload). Revisit later.
bool InstantRestartKeepSaveState();
void InstantRestartBegin();
void InstantRestartEnd();
void SoftRestartRace();
void ProcessInstantRestartInput(bool isPressed, bool holdToTrigger = false);

} // namespace SP
