#include "ErrorMessages.hh"

#include <wchar.h>

#include "sp/net/WiiLink.hh"

namespace MKWServer {

static wchar_t s_errorBuffer[128];

const wchar_t *getErrorMessage(s32 errorCode) {
    SP_LOG("Recieved Error: %d", errorCode);

    switch (errorCode) {
    default:
        swprintf(s_errorBuffer, 128, L"Failed to connect to\n%s!", WWFC_DOMAIN);
        return s_errorBuffer;
    }
}

} // namespace MKWServer
