#pragma once

#include "game/ui/AwardDemoCongratulations.hh"
#include "game/ui/AwardDemoResultItem.hh"
#include "game/ui/page/Page.hh"

namespace UI {

// The awards after an offline battle, free-for-all or our teams (from mkw-sp). Only created in
// the AwardsBT section (see Section::createPage): the GP and VS awards keep the game's page. The
// battle-specific steps have their own names, the game's initType, initCongratulations and
// initItems stay as they are.
class AwardPage : public Page {
public:
    AwardPage();
    ~AwardPage() override;

    void onInit() override;
    void onActivate() override;
    void beforeInAnim() override;
    void afterCalc() override;
    TypeInfo *getTypeInfo() const override;

private:
    void onFront(u32 localPlayerId);

    void initConfig();
    void initCup();
    void initBattleType();
    void initBattleCongratulations();
    void initBattleItems();
    void initBattleTeams();

    template <typename T>
    using H = typename T::template Handler<AwardPage>;

    PageInputManager m_inputManager;
    H<PageInputManager> m_onFront{this, &AwardPage::onFront};
    u8 _0198[0x01a0 - 0x0198];
    LayoutUIControl m_cupDisplay;
    u8 _0314[0x0488 - 0x0314]; // Unused
    AwardDemoCongratulations m_congratulations;
    AwardDemoResultItem m_items[12];
    u8 _176c[0x176d - 0x176c];
    u8 m_bestRank;
    u8 m_localPlayerCount;
    u8 m_playerCount;
    LayoutUIControl m_teams[6]; // Added
};
static_assert(sizeof(AwardPage) == 0x1770 + sizeof(LayoutUIControl) * 6);

} // namespace UI
