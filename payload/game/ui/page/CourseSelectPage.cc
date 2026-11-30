// See LICENSE-mkw-sp

#include "CourseSelectPage.hh"

#include "egg/core/eggHeap.h"
#include "egg/core/eggSystem.hh"
#include "game/host_system/Scene.hh"
#include "game/system/RaceConfig.hh"
#include "game/system/RootScene.hh"
#include "game/system/SaveManager.hh"
#include "game/ui/SectionManager.hh"
#include "game/ui/page/RaceConfirmPage.hh"

#include <sp/storage/Storage.hh>

#include <cstdio>
#include <cstring>

extern "C" {
#include <revolution/mem/expHeap.h>

// Bypass our REPLACE wrapper that panics on null — soft-fail instead.
void *REPLACED(MEMAllocFromExpHeapEx)(MEMHeapHandle heap, u32 size, int align);
}

namespace UI {

u8 *CourseSelectPage::s_thumbStorage = nullptr;

namespace {

u8 *SoftAllocFromHeap(EGG::Heap *heap, u32 size) {
    if (!heap) {
        return nullptr;
    }
    auto *egg = reinterpret_cast<EGG_Heap *>(heap);
    auto handle = reinterpret_cast<MEMHeapHandle>(egg->heapHandle);
    if (!handle) {
        return nullptr;
    }
    return static_cast<u8 *>(REPLACED(MEMAllocFromExpHeapEx)(handle, size, 0x20));
}

} // namespace

bool CourseSelectPage::EnsureThumbStorage() {
    if (s_thumbStorage) {
        return true;
    }

    // Prefer RootScene MEM2, then system MEM2. Never use default `new` — our
    // MEMAllocFromExpHeapEx REPLACE panics on null; soft-alloc via REPLACED instead.
    EGG::Heap *heaps[] = {
            System::RootScene::Instance() ? System::RootScene::Instance()->m_heapCollection.mem2 :
                                            nullptr,
            EGG::TSystem::Instance().eggRootMEM2(),
    };

    for (EGG::Heap *heap : heaps) {
        s_thumbStorage = SoftAllocFromHeap(heap, ThumbStorageSize);
        if (s_thumbStorage) {
            return true;
        }
    }

    // Course names still work; previews stay off until memory is available.
    return false;
}

u8 *CourseSelectPage::plane(u32 buttonIndex, u8 channel) {
    return s_thumbStorage + (buttonIndex * 3 + channel) * PlaneSize;
}

CourseSelectPage::CourseSelectPage() = default;

CourseSelectPage::~CourseSelectPage() = default;

PageId CourseSelectPage::getReplacement() {
    return m_replacement;
}

void CourseSelectPage::onInit() {
    m_filter = {false, false};
    m_sheetCount = 1;
    m_sheetIndex = 0;
    m_lastSelected = 0;
    m_thumbsEnabled = EnsureThumbStorage();

    m_inputManager.init(0x1, false);
    setInputManager(&m_inputManager);
    m_inputManager.setWrappingMode(MultiControlInputManager::WrappingMode::Neither);

    initChildren(5 + m_buttons.size());
    insertChild(0, &m_pageTitleText, 0);
    insertChild(1, &m_sheetSelect, 0);
    insertChild(2, &m_sheetLabel, 0);
    insertChild(3, &m_scrollBar, 0);
    insertChild(4, &m_backButton, 0);
    for (size_t i = 0; i < m_buttons.size(); i++) {
        insertChild(5 + i, &m_buttons[i], 0);
    }

    m_pageTitleText.load(false);
    for (size_t i = 0; i < m_buttons.size(); i++) {
        m_buttons[i].load(i);
        m_buttons[i].setVisible(false);
        m_buttons[i].setPlayerFlags(0);
    }

    m_sheetSelect.load("button", "CourseSelectArrowRight", "ButtonArrowRight", "CourseSelectArrowLeft",
            "ButtonArrowLeft", 0x1, false, false);
    m_sheetLabel.load("control", "CourseSelectPageNum", "CourseSelectPageNum", NULL);
    m_scrollBar.load(m_sheetCount, m_sheetIndex, "button", "CourseSelectScrollBar",
            "CourseSelectScrollBar", 0x1, false, false);
    m_backButton.load("button", "Back", "ButtonBack", 0x1, false, true);

    m_inputManager.setHandler(MenuInputManager::InputId::Back, &m_onBack, false, false);
    for (size_t i = 0; i < m_buttons.size(); i++) {
        m_buttons[i].setFrontHandler(&m_onButtonFront, false);
        m_buttons[i].setSelectHandler(&m_onButtonSelect, false);
    }
    m_sheetSelect.setRightHandler(&m_onSheetSelectRight);
    m_sheetSelect.setLeftHandler(&m_onSheetSelectLeft);
    m_scrollBar.setChangeHandler(&m_onScrollBarChange);
    m_backButton.setFrontHandler(&m_onBackButtonFront, false);

    m_pageTitleText.setMessage(3405);

    m_sheetSelect.setVisible(m_sheetCount > 1);
    m_sheetSelect.setPlayerFlags(m_sheetCount <= 1 ? 0x0 : 0x1);

    auto sectionId = SectionManager::Instance()->currentSection()->id();
    switch (sectionId) {
    case SectionId::SingleChangeDriver:
    case SectionId::SingleChangeCourse:
    case SectionId::SingleSelectVSCourse:
    case SectionId::SingleSelectBTCourse:
    case SectionId::SingleChangeGhostData:
        filter();
        break;
    default:
        break;
    }
}

void CourseSelectPage::onActivate() {
    m_replacement = PageId::None;
    // Retry once on activate in case scene MEM2 was not ready during addPage.
    if (!m_thumbsEnabled) {
        m_thumbsEnabled = EnsureThumbStorage();
    }
    filter();
}

void CourseSelectPage::beforeCalc() {
    if (!m_thumbsEnabled) {
        return;
    }
    if (m_thumbCooldown > 0) {
        --m_thumbCooldown;
        return;
    }
    if (m_thumbsDirty) {
        loadNextThumbnail();
    }
}

void CourseSelectPage::onRefocus() {
    auto *section = SectionManager::Instance()->currentSection();
    auto *raceConfig = System::RaceConfig::Instance();
    auto *raceConfirmPage = section->page<PageId::RaceConfirm>();
    if (raceConfirmPage && raceConfirmPage->hasConfirmed()) {
        if (raceConfig->menuScenario().gameMode == System::RaceConfig::GameMode::OfflineBT) {
            changeSection(SectionId::BTDemo, Anim::Next, 0.0f);
        } else {
            changeSection(SectionId::VSDemo, Anim::Next, 0.0f);
        }
    }
}

u32 CourseSelectPage::sheetIndex() const {
    return m_sheetIndex;
}

u32 CourseSelectPage::lastSelected() const {
    return m_lastSelected;
}

void CourseSelectPage::filter() {
    auto &menuScenario = System::RaceConfig::Instance()->menuScenario();
    SP::CourseDatabase::Filter defaultFilter = {menuScenario.isVs(), menuScenario.isBattle()};
    if (!defaultFilter.race && !defaultFilter.battle) {
        defaultFilter = {true, false};
    }
    filter(defaultFilter);
}

void CourseSelectPage::filter(const SP::CourseDatabase::Filter &filter) {
    m_filter = filter;

    auto &courseDatabase = SP::CourseDatabase::Instance();
    u32 count = courseDatabase.count(m_filter);
    m_sheetCount = count == 0 ? 0 : (count + m_buttons.size() - 1) / m_buttons.size();
    if (auto selection = courseDatabase.loadSelection()) {
        m_sheetIndex = *selection / m_buttons.size();
        m_lastSelected = *selection % m_buttons.size();
    } else {
        m_sheetIndex = 0;
        m_lastSelected = 0;
    }
    if (m_sheetCount > 0 && m_sheetIndex >= m_sheetCount) {
        m_sheetIndex = m_sheetCount - 1;
    }
    m_scrollBar.reconfigure(m_sheetCount, m_sheetIndex, m_sheetCount >= 4 ? 0x1 : 0x0);

    m_sheetSelect.setVisible(m_sheetCount > 1);
    m_sheetSelect.setPlayerFlags(m_sheetCount <= 1 ? 0x0 : 0x1);

    refresh();

    if (m_buttons[m_lastSelected].getVisible()) {
        m_buttons[m_lastSelected].selectDefault(0);
    }
}

void CourseSelectPage::refreshSelection(u32 selection) {
    auto &courseDatabase = SP::CourseDatabase::Instance();
    courseDatabase.saveSelection(selection);

    m_sheetIndex = selection / m_buttons.size();
    m_lastSelected = selection % m_buttons.size();

    m_scrollBar.reconfigure(m_sheetCount, m_sheetIndex, m_sheetCount >= 4 ? 0x1 : 0x0);

    refresh();

    m_buttons[m_lastSelected].selectDefault(0);
}

void CourseSelectPage::onBack(u32 /* localPlayerId */) {
    onBackCommon(0.0f);
}

void CourseSelectPage::onButtonFront(PushButton *button, u32 /* localPlayerId */) {
    u32 courseIndex = m_sheetIndex * m_buttons.size() + button->m_index;
    auto &courseDatabase = SP::CourseDatabase::Instance();
    auto &entry = courseDatabase.entry(m_filter, courseIndex);
    courseDatabase.saveSelection(courseIndex);

    auto &menuScenario = System::RaceConfig::Instance()->menuScenario();
    menuScenario.courseId = entry.courseId;

    if (menuScenario.gameMode == System::RaceConfig::GameMode::TimeAttack) {
        m_replacement = PageId::TimeAttackTop;
        startReplace(Anim::Next, button->getDelay());
    } else {
        push(PageId::RaceConfirm, Anim::Next);
    }
}

void CourseSelectPage::onButtonSelect(PushButton *button, u32 /* localPlayerId */) {
    m_lastSelected = button->m_index;
}

void CourseSelectPage::onSheetSelectRight(SheetSelectControl * /* control */,
        u32 /* localPlayerId */) {
    if (m_sheetIndex == m_sheetCount - 1) {
        m_sheetIndex = 0;
    } else {
        ++m_sheetIndex;
    }

    refresh();

    m_lastSelected = m_lastSelected / 3 * 3 + 0;
    while (!m_buttons[m_lastSelected].getVisible()) {
        --m_lastSelected;
    }
    m_buttons[m_lastSelected].select(0);

    m_scrollBar.m_chosen = m_sheetIndex;
}

void CourseSelectPage::onSheetSelectLeft(SheetSelectControl * /* control */,
        u32 /* localPlayerId */) {
    if (m_sheetIndex == 0) {
        m_sheetIndex = m_sheetCount - 1;
    } else {
        --m_sheetIndex;
    }

    refresh();

    m_lastSelected = m_lastSelected / 3 * 3 + 2;
    while (!m_buttons[m_lastSelected].getVisible()) {
        --m_lastSelected;
    }
    m_buttons[m_lastSelected].select(0);

    m_scrollBar.m_chosen = m_sheetIndex;
}

void CourseSelectPage::onScrollBarChange(ScrollBar * /* scrollBar */, u32 /* localPlayerId */,
        u32 chosen) {
    m_sheetIndex = chosen;

    refresh();
}

void CourseSelectPage::onBackButtonFront(PushButton *button, u32 /* localPlayerId */) {
    onBackCommon(button->getDelay());
}

void CourseSelectPage::onBackCommon(f32 delay) {
    auto sectionId = SectionManager::Instance()->currentSection()->id();
    if (sectionId == SectionId::Multi) {
        m_replacement = PageId::MultiDriftSelect;
    } else {
        m_replacement = PageId::DriftSelect;
    }
    startReplace(Anim::Prev, delay);
}

void CourseSelectPage::refresh() {
    s32 count = SP::CourseDatabase::Instance().count(m_filter);
    auto *saveManager = System::SaveManager::Instance();
    for (size_t i = 0; i < m_buttons.size(); i++) {
        u32 courseIndex = m_sheetIndex * m_buttons.size() + i;
        if (courseIndex < static_cast<u32>(count)) {
            m_buttons[i].setVisible(true);
            m_buttons[i].setPlayerFlags(1 << 0);

            auto &entry = SP::CourseDatabase::Instance().entry(m_filter, courseIndex);
            auto courseId = static_cast<u32>(entry.courseId);
            m_buttons[i].refresh(courseId < 32 ? 9300 + courseId : 9400 - 32 + courseId);

            if (m_thumbsEnabled) {
                Sha1 sha1 = saveManager->courseSHA1(entry.courseId);
                if (m_loadedSha1s[i] && *m_loadedSha1s[i] == sha1) {
                    m_buttons[i].setPaneVisible("picture_base", true);
                } else {
                    m_buttons[i].setPaneVisible("picture_base", false);
                    m_loadedSha1s[i].reset();
                }
            } else {
                m_buttons[i].setPaneVisible("picture_base", false);
            }
        } else {
            m_buttons[i].setVisible(false);
            m_buttons[i].setPlayerFlags(0);
            m_loadedSha1s[i].reset();
        }
    }

    m_sheetLabel.setVisible(m_sheetCount != 0);
    MessageInfo info{};
    info.intVals[0] = m_sheetIndex + 1;
    info.intVals[1] = m_sheetCount;
    m_sheetLabel.setMessageAll(2009, &info);

    requestThumbnailReload();
}

void CourseSelectPage::requestThumbnailReload() {
    if (!m_thumbsEnabled) {
        m_thumbsDirty = false;
        return;
    }
    m_thumbLoadIndex = 0;
    m_thumbsDirty = true;
    m_thumbCooldown = 4;
}

void CourseSelectPage::loadNextThumbnail() {
    auto *saveManager = System::SaveManager::Instance();
    s32 count = SP::CourseDatabase::Instance().count(m_filter);

    while (m_thumbLoadIndex < m_buttons.size()) {
        size_t i = m_thumbLoadIndex++;
        u32 courseIndex = m_sheetIndex * m_buttons.size() + i;
        if (courseIndex >= static_cast<u32>(count) || !m_buttons[i].getVisible()) {
            continue;
        }

        auto &entry = SP::CourseDatabase::Instance().entry(m_filter, courseIndex);
        Sha1 sha1 = saveManager->courseSHA1(entry.courseId);
        if (m_loadedSha1s[i] && *m_loadedSha1s[i] == sha1) {
            m_buttons[i].setPaneVisible("picture_base", true);
            continue;
        }

        if (loadThumbnail(i, sha1) != JDR_OK) {
            m_loadedSha1s[i].reset();
            break;
        }

        for (u8 c = 0; c < m_texObjs[i].size(); c++) {
            m_buttons[i].refresh(c, m_texObjs[i][c]);
        }
        m_buttons[i].setPaneVisible("picture_base", true);
        m_loadedSha1s[i] = sha1;
        break;
    }

    if (m_thumbLoadIndex >= m_buttons.size()) {
        m_thumbsDirty = false;
    }
}

JRESULT CourseSelectPage::loadThumbnail(u32 buttonIndex, Sha1 courseSha1) {
    char path[64];
    auto hex = sha1ToHex(courseSha1);
    snprintf(path, std::size(path), "/thumbnails/%s.jpg", hex.data());

    auto file = SP::Storage::OpenRO(path);
    if (!file) {
        return JDR_INP;
    }

    Context context{this, buttonIndex, std::move(*file), 0};

    u8 buffer[0x3000];
    JDEC jdec;
    if (auto result = jd_prepare(&jdec, ReadCompressedThumbnail, buffer, sizeof(buffer), &context);
            result != JDR_OK) {
        return result;
    }

    u32 outW = (jdec.width + ((1u << JdScale) - 1)) >> JdScale;
    u32 outH = (jdec.height + ((1u << JdScale) - 1)) >> JdScale;
    if (outW > MaxThumbnailWidth || outH > MaxThumbnailHeight) {
        return JDR_FMT2;
    }

    if (auto result = jd_decomp(&jdec, WriteUncompressedThumbnail, JdScale); result != JDR_OK) {
        return result;
    }

    for (u8 c = 0; c < 3; c++) {
        u8 *pix = plane(buttonIndex, c);
        DCFlushRange(pix, PlaneSize);
        GXInitTexObj(&m_texObjs[buttonIndex][c], pix, outW, outH, GX_TF_I8, GX_CLAMP, GX_CLAMP,
                GX_FALSE);
    }

    return JDR_OK;
}

size_t CourseSelectPage::ReadCompressedThumbnail(JDEC *jdec, uint8_t *buffer, size_t size) {
    auto *context = reinterpret_cast<Context *>(jdec->device);

    if (context->offset + size > context->file.size()) {
        size = context->file.size() - context->offset;
    }

    if (buffer) {
        if (!context->file.read(buffer, size, context->offset)) {
            return 0;
        }
    }

    context->offset += size;
    return size;
}

int CourseSelectPage::WriteUncompressedThumbnail(JDEC *jdec, void *bitmap, JRECT *rect) {
    auto *context = reinterpret_cast<Context *>(jdec->device);

    auto *pixels = reinterpret_cast<const u8 *>(bitmap);
    u16 outWidth = static_cast<u16>(jdec->width >> jdec->scale);
    u16 bwidth = outWidth / 8;
    for (u16 y = rect->top; y <= rect->bottom; y++) {
        u16 by = y / 4;
        u16 ly = y % 4;
        for (u16 x = rect->left; x <= rect->right; x++) {
            u16 bx = x / 8;
            u16 lx = x % 8;
            u32 index = (by * bwidth + bx) * (4 * 8) + ly * 8 + lx;
            for (u8 c = 0; c < 3; c++) {
                context->page->plane(context->buttonIndex, c)[index] = *pixels++;
            }
        }
    }
    return 1;
}

} // namespace UI
