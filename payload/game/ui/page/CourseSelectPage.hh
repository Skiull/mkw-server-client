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
#include <atomic>

extern "C" {
#include <revolution.h>
#include <vendor/tjpgd/tjpgd.h>
}

namespace UI {

// The thumbnails are decoded by a worker thread, like in the release: three sheets worth of
// courses (the previous, current and next ones) are kept decoded so that flipping through the
// sheets is instant, and the game thread never waits for the SD card or the JPEG decoder.
class CourseSelectPage : public Page {
public:
    CourseSelectPage();
    CourseSelectPage(const CourseSelectPage &) = delete;
    CourseSelectPage(CourseSelectPage &&) = delete;
    ~CourseSelectPage() override;

    PageId getReplacement() override;
    void onInit() override;
    void onDeinit() override;
    void onActivate() override;
    void afterCalc() override;
    void onRefocus() override;

    u32 sheetIndex() const;
    u32 lastSelected() const;

    void filter();
    void filter(const SP::CourseDatabase::Filter &filter);
    void refreshSelection(u32 selection);

private:
    enum class Request {
        None,
        Change,
        Stop,
    };

    struct Context {
        CourseSelectPage *page;
        u32 i;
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
    bool allocateThumbnailStorage();
    void freeThumbnailStorage();
    void loadThumbnails();
    JRESULT loadThumbnail(u32 i, Sha1 courseSha1);

    static void *LoadThumbnails(void *arg);
    static size_t ReadCompressedThumbnail(JDEC *jdec, uint8_t *buffer, size_t size);
    static int WriteUncompressedThumbnail(JDEC *jdec, void *bitmap, JRECT *rect);

    template <typename T>
    using H = typename T::template Handler<CourseSelectPage>;

    static constexpr u32 ButtonCount = 9;
    // Previous sheet, current sheet and next sheet.
    static constexpr u32 SlotCount = 3 * ButtonCount;
    // The bundled thumbnails are 240x135.
    static constexpr u32 MaxThumbnailWidth = 240;
    static constexpr u32 MaxThumbnailHeight = 136;
    static_assert(MaxThumbnailWidth % 8 == 0);
    static_assert(MaxThumbnailHeight % 4 == 0);
    static constexpr u32 PlaneSize = MaxThumbnailHeight * MaxThumbnailWidth;
    static_assert(PlaneSize % 0x20 == 0);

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

    // Shared with the worker thread, protected by disabling interrupts.
    Request m_request = Request::None;
    std::array<u32, SlotCount> m_databaseIds;
    std::array<u32, SlotCount> m_courseIds;

    // Written by the worker thread, consumed in afterCalc.
    std::array<std::atomic<bool>, SlotCount> m_thumbnailChanged;
    // The buffers and texture objects move between slots, so they're only touched by the worker
    // thread, except in afterCalc for slots that were flagged as changed.
    std::array<std::array<u8 *, 3>, SlotCount> m_buffers;
    std::array<std::array<GXTexObj, 3>, SlotCount> m_texObjs;

    // One MEM2 block holding the three planes of every slot that fits; slots past m_slotCount
    // have no buffers and are never requested.
    u8 *m_storage = nullptr;
    u32 m_slotCount = 0;

    bool m_threadStarted = false;
    OSThreadQueue m_queue;
    u8 m_stack[0x5000 /* 20 KiB */];
    OSThread m_thread;
};

} // namespace UI
