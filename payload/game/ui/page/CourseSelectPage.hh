// See LICENSE-mkw-sp

#pragma once

#include "game/ui/ScrollBar.hh"
#include "game/ui/SheetSelectControl.hh"
#include "game/ui/ctrl/CourseSelectButton.hh"
#include "game/ui/ctrl/CtrlMenuBackButton.hh"
#include "game/ui/ctrl/CtrlMenuPageTitleText.hh"
#include "game/ui/page/Page.hh"

#include <sp/CourseDatabase.hh>
#include <sp/ShaUtil.hh>
#include <sp/storage/Storage.hh>

#include <array>
#include <optional>

extern "C" {
#include <revolution.h>
#include <vendor/tjpgd/tjpgd.h>
}

namespace UI {

class CourseSelectPage : public Page {
public:
    CourseSelectPage();
    CourseSelectPage(const CourseSelectPage &) = delete;
    CourseSelectPage(CourseSelectPage &&) = delete;
    ~CourseSelectPage() override;

    PageId getReplacement() override;
    void onInit() override;
    void onActivate() override;
    void onRefocus() override;
    void beforeCalc() override;

    u32 sheetIndex() const;
    u32 lastSelected() const;

    void filter();
    void filter(const SP::CourseDatabase::Filter &filter);
    void refreshSelection(u32 selection);

private:
    // Quarter-res (~62 KiB total) soft-alloc'd from scene MEM2; never panics on OOM.
    static constexpr u32 MaxThumbnailWidth = 64;
    static constexpr u32 MaxThumbnailHeight = 36;
    static_assert(MaxThumbnailWidth % 8 == 0);
    static_assert(MaxThumbnailHeight % 4 == 0);
    static constexpr u8 JdScale = 2;
    static constexpr u32 ButtonCount = 9;
    static constexpr u32 PlaneSize = MaxThumbnailHeight * MaxThumbnailWidth;
    static constexpr u32 ThumbStorageSize = ButtonCount * 3 * PlaneSize;

    struct Context {
        CourseSelectPage *page;
        u32 buttonIndex;
        SP::Storage::FileHandle file;
        u32 offset;
    };

    void onBack(u32 localPlayerId);
    void onButtonFront(PushButton *button, u32 localPlayerId);
    void onButtonSelect(PushButton *button, u32 localPlayerId);
    void onSheetSelectRight(SheetSelectControl *control, u32 localPlayerId);
    void onSheetSelectLeft(SheetSelectControl *control, u32 localPlayerId);
    void onScrollBarChange(ScrollBar *scrollBar, u32 localPlayerId, u32 chosen);
    void onBackButtonFront(PushButton *button, u32 localPlayerId);

    void onBackCommon(f32 delay);
    void refresh();
    void requestThumbnailReload();
    void loadNextThumbnail();
    JRESULT loadThumbnail(u32 buttonIndex, Sha1 courseSha1);
    u8 *plane(u32 buttonIndex, u8 channel);

    static bool EnsureThumbStorage();
    static size_t ReadCompressedThumbnail(JDEC *jdec, uint8_t *buffer, size_t size);
    static int WriteUncompressedThumbnail(JDEC *jdec, void *bitmap, JRECT *rect);

    template <typename T>
    using H = typename T::template Handler<CourseSelectPage>;

    MultiControlInputManager m_inputManager;
    CtrlMenuPageTitleText m_pageTitleText;
    std::array<CourseSelectButton, ButtonCount> m_buttons;
    SheetSelectControl m_sheetSelect;
    LayoutUIControl m_sheetLabel;
    ScrollBar m_scrollBar;
    CtrlMenuBackButton m_backButton;
    H<MultiControlInputManager> m_onBack{this, &CourseSelectPage::onBack};
    H<PushButton> m_onButtonFront{this, &CourseSelectPage::onButtonFront};
    H<PushButton> m_onButtonSelect{this, &CourseSelectPage::onButtonSelect};
    H<SheetSelectControl> m_onSheetSelectRight{this, &CourseSelectPage::onSheetSelectRight};
    H<SheetSelectControl> m_onSheetSelectLeft{this, &CourseSelectPage::onSheetSelectLeft};
    H<ScrollBar> m_onScrollBarChange{this, &CourseSelectPage::onScrollBarChange};
    H<PushButton> m_onBackButtonFront{this, &CourseSelectPage::onBackButtonFront};
    PageId m_replacement;
    SP::CourseDatabase::Filter m_filter;
    u32 m_sheetCount;
    u32 m_sheetIndex;
    u32 m_lastSelected;
    std::array<std::array<GXTexObj, 3>, ButtonCount> m_texObjs{};
    std::array<std::optional<Sha1>, ButtonCount> m_loadedSha1s{};
    u32 m_thumbLoadIndex = 0;
    bool m_thumbsDirty = false;
    u32 m_thumbCooldown = 0;
    bool m_thumbsEnabled = false;

    // One MEM2 block for all button planes; shared across CourseSelectPage instances.
    static u8 *s_thumbStorage;
};

} // namespace UI
