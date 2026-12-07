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

    // Same widescreen corrections as the release: the text keeps its width, and the thumbnail is
    // stretched back to its aspect ratio.
    auto *section = SectionManager::Instance()->currentSection();
    f32 scale = section->scaleFor().x;
    if (scale > 0.0f) {
        const char *paneNames[4] = {"text_shadow", "text", "text_light_01", "text_light_02"};
        for (size_t p = 0; p < std::size(paneNames); p++) {
            auto *pane = m_mainLayout.findPaneByName(paneNames[p]);
            if (pane) {
                pane->m_width /= scale;
            }
        }

        auto *pane = m_mainLayout.findPaneByName("picture_base");
        if (pane) {
            auto *material = pane->getMaterial();
            if (material && material->getTexSRTNum() == 1) {
                auto *texSRTs = material->getTexSRTAry();
                if (texSRTs) {
                    texSRTs[0].scale.y = scale;
                }
            }
        }
    }

    // The game's "?" (hatena) picture sits behind picture_base. picture_base stays hidden until
    // the page has decoded the course's thumbnail into it.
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
