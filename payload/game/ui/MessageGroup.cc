#include "MessageGroup.hh"

#include "sp/net/mkw_server/ErrorMessages.hh"
extern "C" {
#include <revolution/dwc/DWCAuth.h>
}

namespace UI {

const wchar_t *MessageGroup::getMessage(int slot) {
    s32 error = DWCi_Auth_GetErrorCode();

    // OnPayloadRecieved in WiiLink.cc sets the Auth error to -1 on success
    if (error < -1) {
        return MKWServer::getErrorMessage(error);
    }

    return REPLACED(getMessage)(slot);
}

} // namespace UI
