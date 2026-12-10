#pragma once

#include <Common.h>

// Exposed to C because UDP packets from mkw-server are dispatched in
// DWCi_GT2UnrecognizedMessageCallback (DWCTransport.c).

extern "C" bool GameHash_isChallengePacket(const u8 *message, s32 len);

extern "C" void GameHash_handleChallengePacket(const u8 *message, s32 len);
