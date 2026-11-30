// See LICENSE-mkw-sp

#include "CourseSelectButton.hh"

#include "game/ui/SectionManager.hh"

#include <cstdio>

namespace UI {

CourseSelectButton::CourseSelectButton() = default;

CourseSelectButton::~CourseSelectButton() = default;

void CourseSelectButton::load(u32 i) {
    char variant[0x20];
    snprintf(variant, std::size(variant), "Button%u", i);
    PushButton::load("button", "CourseSelectButton", variant, 0x1, false, false);
    m_index = i;

    // Hatena "?" stays visible until a thumbnail is applied to picture_base.
    if (m_mainLayout.findPaneByName("picture_base")) {
        setPaneVisible("picture_base", false);
    }
}

void CourseSelectButton::refresh(u32 messageId) {
    setMessageAll(messageId);
}

void CourseSelectButton::refresh(u8 c, const GXTexObj &texObj) {
    auto *pane = m_mainLayout.findPaneByName("picture_base");
    if (!pane) {
        return;
    }
    auto *material = pane->getMaterial();
    if (!material || c >= material->getTextureNum()) {
        return;
    }
    auto *texMaps = material->getTexMapAry();
    if (!texMaps) {
        return;
    }
    texMaps[c] = nw4r::lyt::TexMap(texObj);
}

} // namespace UI
