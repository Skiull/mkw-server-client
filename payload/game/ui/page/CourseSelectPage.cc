// Optimized for size: the payload must stay below the loader at 0x80b00000 (see sp/crtsavres.S).
#pragma GCC optimize("Os")

// See LICENSE-mkw-sp

#include "CourseSelectPage.hh"

#include "egg/core/eggSystem.hh"
#include "game/host_system/Scene.hh"
#include "game/system/RaceConfig.hh"
#include "game/system/RootScene.hh"
#include "game/system/SaveManager.hh"
#include "game/ui/SectionManager.hh"
#include "game/ui/page/RaceConfirmPage.hh"

#include <sp/ScopeLock.hh>
#include <sp/storage/Storage.hh>

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <limits>

extern "C" {
#include <egg/core/eggHeap.h>
}

namespace UI {

namespace {

constexpr u32 InvalidId = std::numeric_limits<u32>::max();

} // namespace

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

    m_sheetSelect.load("button", "CourseSelectArrowRight", "ButtonArrowRight",
            "CourseSelectArrowLeft", "ButtonArrowLeft", 0x1, false, false);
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

    m_databaseIds.fill(InvalidId);
    m_courseIds.fill(0);
    for (auto &changed : m_thumbnailChanged) {
        changed = false;
    }
    memset(m_texObjs.data(), 0, sizeof(m_texObjs));
    allocateThumbnailStorage();

    m_request = Request::None;
    if (m_slotCount != 0) {
        OSInitThreadQueue(&m_queue);
        u8 *stackTop = m_stack + sizeof(m_stack);
        OSCreateThread(&m_thread, LoadThumbnails, this, stackTop, sizeof(m_stack), 24, 0);
        OSResumeThread(&m_thread);
        m_threadStarted = true;
    }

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

void CourseSelectPage::onDeinit() {
    if (m_threadStarted) {
        {
            SP::ScopeLock<SP::NoInterrupts> lock;
            m_request = Request::Stop;
        }
        OSWakeupThread(&m_queue);
        OSJoinThread(&m_thread, nullptr);
        OSDetachThread(&m_thread);
        m_threadStarted = false;
    }
    freeThumbnailStorage();
}

void CourseSelectPage::onActivate() {
    m_replacement = PageId::None;
    filter();
}

void CourseSelectPage::afterCalc() {
    SP::ScopeLock<SP::NoInterrupts> lock;
    bool changed = false;
    for (size_t i = 0; i < m_buttons.size(); i++) {
        if (m_thumbnailChanged[i]) {
            for (u8 c = 0; c < m_texObjs[i].size(); c++) {
                m_buttons[i].refresh(c, m_texObjs[i][c]);
            }
            m_thumbnailChanged[i] = false;
            m_buttons[i].setPaneVisible("picture_base", true);
            changed = true;
        }
    }
    if (changed) {
        GXInvalidateTexAll();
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
    auto &courseDatabase = SP::CourseDatabase::Instance();
    s32 count = courseDatabase.count(m_filter);
    s32 buttonCount = static_cast<s32>(m_buttons.size());

    {
        SP::ScopeLock<SP::NoInterrupts> lock;

        // The slots hold the courses of the current sheet (slots 0 to 8), then the previous sheet
        // and the next one (wrapping around), so that sheet changes find their thumbnails ready.
        m_databaseIds.fill(InvalidId);
        if (count > 0) {
            s32 start = (-1 + static_cast<s32>(m_sheetIndex)) * buttonCount;
            s32 end = start + 3 * buttonCount;
            s32 start_offset = 0;
            s32 end_offset = 0;
            if (start < 0 && end < count) {
                start = count + start;
                start_offset = std::max(end - start, 0);
            } else if (start >= 0 && end > count) {
                end = end - count;
                end_offset = std::min(start - end, 0);
            } else if (start < 0 && end >= count) {
                start_offset = -start;
                end_offset = count - end;
                start = 0;
                end = count;
            }
            for (s32 i = 0; i < 3 * buttonCount; i++) {
                size_t j = i;
                if (j < m_buttons.size()) {
                    j += m_buttons.size();
                } else if (j < 2 * m_buttons.size()) {
                    j -= m_buttons.size();
                }
                if (j >= m_slotCount) {
                    continue;
                }
                if (i >= start_offset && i < 3 * buttonCount + end_offset) {
                    auto &entry = courseDatabase.entry(m_filter,
                            (start + i - start_offset) % count);
                    m_databaseIds[j] = entry.databaseId;
                    m_courseIds[j] = static_cast<u32>(entry.courseId);
                }
            }
        }

        if (m_threadStarted) {
            m_request = Request::Change;
            OSWakeupThread(&m_queue);
        }
    }

    for (size_t i = 0; i < m_buttons.size(); i++) {
        u32 courseIndex = m_sheetIndex * m_buttons.size() + i;
        if (courseIndex < static_cast<u32>(count)) {
            m_buttons[i].setVisible(true);
            m_buttons[i].setPlayerFlags(1 << 0);

            auto &entry = courseDatabase.entry(m_filter, courseIndex);
            auto courseId = static_cast<u32>(entry.courseId);
            m_buttons[i].refresh(courseId < 32 ? 9300 + courseId : 9400 - 32 + courseId);
        } else {
            m_buttons[i].setVisible(false);
            m_buttons[i].setPlayerFlags(0);
        }
    }

    m_sheetLabel.setVisible(m_sheetCount != 0);
    MessageInfo info{};
    info.intVals[0] = m_sheetIndex + 1;
    info.intVals[1] = m_sheetCount;
    m_sheetLabel.setMessageAll(2009, &info);
}

// Allocates the thumbnail planes without ever panicking: the preferred size is the release's three
// sheets; if that doesn't fit, only the current sheet is decoded; if even that doesn't fit, the
// "?" pictures stay. The heap the release's `new` would use (the current one) is tried first.
bool CourseSelectPage::allocateThumbnailStorage() {
    m_storage = nullptr;
    m_slotCount = 0;
    for (auto &slot : m_buffers) {
        slot.fill(nullptr);
    }

    auto *rootScene = System::RootScene::Instance();
    EGG::Heap *heaps[] = {
            nullptr, // The current heap
            rootScene ? rootScene->m_heapCollection.mem2 : nullptr,
            EGG::TSystem::Instance().eggRootMEM2(),
    };
    const u32 slotCounts[] = {SlotCount, ButtonCount};

    for (u32 slotCount : slotCounts) {
        u32 size = slotCount * 3 * PlaneSize;
        for (size_t h = 0; h < std::size(heaps); h++) {
            auto *storage = static_cast<u8 *>(
                    spTryAlloc(size, 0x20, reinterpret_cast<EGG_Heap *>(heaps[h])));
            if (!storage) {
                SP_LOG("CourseSelectPage: %u bytes don't fit in heap #%u", size,
                        static_cast<u32>(h));
                continue;
            }

            m_storage = storage;
            m_slotCount = slotCount;
            for (u32 i = 0; i < slotCount; i++) {
                for (u32 c = 0; c < 3; c++) {
                    m_buffers[i][c] = storage + (i * 3 + c) * PlaneSize;
                }
            }
            SP_LOG("CourseSelectPage: %u thumbnail slots (%u bytes, heap #%u)", slotCount, size,
                    static_cast<u32>(h));
            return true;
        }
    }

    SP_LOG("CourseSelectPage: not enough memory for thumbnails");
    return false;
}

void CourseSelectPage::freeThumbnailStorage() {
    if (m_storage) {
        spFree(m_storage);
    }
    m_storage = nullptr;
    m_slotCount = 0;
    for (auto &slot : m_buffers) {
        slot.fill(nullptr);
    }
}

void CourseSelectPage::loadThumbnails() {
    std::array<u32, SlotCount> databaseIds;
    databaseIds.fill(InvalidId);

    while (true) {
        std::array<u32, SlotCount> requestedDatabaseIds{};
        std::array<u32, SlotCount> requestedCourseIds{};
        {
            SP::ScopeLock<SP::NoInterrupts> lock;
            switch (m_request) {
            case Request::None:
                OSSleepThread(&m_queue);
                continue;
            case Request::Stop:
                return;
            default:
                break;
            }
            requestedDatabaseIds = m_databaseIds;
            requestedCourseIds = m_courseIds;
            m_request = Request::None;
        }

        // Thumbnails that are already decoded just change slots.
        for (u32 i = 0; i < requestedDatabaseIds.size(); i++) {
            if (requestedDatabaseIds[i] == InvalidId) {
                continue;
            }
            SP::ScopeLock<SP::NoInterrupts> lock;
            auto it = std::find(databaseIds.begin(), databaseIds.end(), requestedDatabaseIds[i]);
            if (it == databaseIds.end()) {
                if (i < m_buttons.size()) {
                    m_buttons[i].setPaneVisible("picture_base", false);
                }
                continue;
            }
            auto j = std::distance(databaseIds.begin(), it);
            requestedDatabaseIds[i] = InvalidId;
            std::swap(databaseIds[i], databaseIds[j]);
            std::swap(m_buffers[i], m_buffers[j]);
            std::swap(m_texObjs[i], m_texObjs[j]);
            m_thumbnailChanged[i] = true;
        }

        // The others are read from the SD card and decoded, current sheet first.
        for (u32 i = 0; i < requestedDatabaseIds.size(); i++) {
            if (requestedDatabaseIds[i] == InvalidId) {
                continue;
            }

            Sha1 courseSha1 = System::SaveManager::Instance()->courseSHA1(
                    static_cast<Registry::Course>(requestedCourseIds[i]));
            JRESULT result = loadThumbnail(i, courseSha1);
            if (result == JDR_OK) {
                databaseIds[i] = requestedDatabaseIds[i];
            } else {
                databaseIds[i] = InvalidId;
            }
            SP::ScopeLock<SP::NoInterrupts> lock;
            if (m_request != Request::None) {
                break;
            }
            if (result == JDR_OK) {
                m_thumbnailChanged[i] = true;
            } else {
                SP_LOG("CourseSelectPage: failed to read thumbnail with error %u",
                        static_cast<u32>(result));
            }
        }
    }
}

JRESULT CourseSelectPage::loadThumbnail(u32 i, Sha1 courseSha1) {
    char path[64];

    auto hex = sha1ToHex(courseSha1);
    snprintf(path, std::size(path), "/thumbnails/%s.jpg", hex.data());

    auto file = SP::Storage::OpenRO(path);
    if (!file) {
        SP_LOG("CourseSelectPage: couldn't open %s", path);
        return JDR_INP;
    }

    Context context{this, i, std::move(*file), 0};

    u8 buffer[0x3000 /* 12 KiB */];
    JDEC jdec;
    if (auto result = jd_prepare(&jdec, ReadCompressedThumbnail, buffer, sizeof(buffer), &context);
            result != JDR_OK) {
        return result;
    }

    if (jdec.width > MaxThumbnailWidth || jdec.height > MaxThumbnailHeight) {
        return JDR_FMT2;
    }

    if (auto result = jd_decomp(&jdec, WriteUncompressedThumbnail, 0); result != JDR_OK) {
        return result;
    }

    for (u8 c = 0; c < m_buffers[i].size(); c++) {
        DCFlushRange(m_buffers[i][c], PlaneSize);
        GXInitTexObj(&m_texObjs[i][c], m_buffers[i][c], jdec.width, jdec.height, GX_TF_I8,
                GX_CLAMP, GX_CLAMP, GX_FALSE);
    }

    return JDR_OK;
}

void *CourseSelectPage::LoadThumbnails(void *arg) {
    reinterpret_cast<CourseSelectPage *>(arg)->loadThumbnails();
    return nullptr;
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

// Writes the decoded RGB pixels as three I8 textures (one per channel), in the GameCube's 8x4
// block layout.
int CourseSelectPage::WriteUncompressedThumbnail(JDEC *jdec, void *bitmap, JRECT *rect) {
    auto *context = reinterpret_cast<Context *>(jdec->device);

    auto *pixels = reinterpret_cast<const u8 *>(bitmap);
    u16 bwidth = (jdec->width + 7) / 8;
    for (u16 y = rect->top; y <= rect->bottom; y++) {
        u16 by = y / 4;
        u16 ly = y % 4;
        for (u16 x = rect->left; x <= rect->right; x++) {
            u16 bx = x / 8;
            u16 lx = x % 8;
            u32 index = (by * bwidth + bx) * (4 * 8) + ly * 8 + lx;
            for (u8 c = 0; c < context->page->m_buffers[context->i].size(); c++) {
                context->page->m_buffers[context->i][c][index] = *pixels++;
            }
        }
    }

    // Stop decoding as soon as another request comes in.
    return context->page->m_request == Request::None;
}

} // namespace UI
