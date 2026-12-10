// See LICENSE-mkw-sp

#pragma once

#include "game/ui/ctrl/Button.hh"

namespace UI {

class CourseSelectButton : public PushButton {
public:
    CourseSelectButton();
    ~CourseSelectButton() override;

    void load(u32 i);
    void refresh(u32 messageId);
    void refresh(u8 c, const GXTexObj &texObj);
};

} // namespace UI
