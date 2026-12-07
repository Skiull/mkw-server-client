#pragma once

#include "game/ui/ctrl/CtrlRaceBase.hh"

namespace UI {

class CtrlRaceBattlePoint : public CtrlRaceBase {
public:
    CtrlRaceBattlePoint();
    ~CtrlRaceBattlePoint() override;

    void REPLACED(init)();
    REPLACE void init() override;
    void REPLACED(calcSelf)();
    REPLACE void calcSelf() override;
    void vf_20() override;
    void vf_28() override;
    const char *getTypeName() override;
    void vf_40() override;

    void load(const char *variant, u32 screenId);
    // Offline battle: our layout (online battle keeps the vanilla one through load()).
    void loadSP(const char *variant, u32 localPlayerId);

private:
    void refresh(u32 score);

    u32 m_score;
};
static_assert(sizeof(CtrlRaceBattlePoint) == 0x19c);

} // namespace UI
