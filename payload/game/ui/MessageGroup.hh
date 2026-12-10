#pragma once

#include <Common.hh>

namespace UI {

class MessageGroup {
public:
    MessageGroup();
    void dt(s32 type);

    const wchar_t *REPLACED(getMessage)(s32 slot);
    REPLACE const wchar_t *getMessage(s32 slot);

private:
    u8 _00[0x14 - 0x00];
};

} // namespace UI
