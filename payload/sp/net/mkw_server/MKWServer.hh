#pragma once

#include <Common.hh>

extern "C" {
#include <revolution.h>
}

#include <sp/net/mkw_server/packets/PingTime.hh>
#include <sp/net/mkw_server/packets/SearchId.hh>
#include <sp/net/mkw_server/race_verification/Config.hh>
#include <sp/net/mkw_server/race_verification/RaceManager.hh>

namespace MKWServer {

enum class SearchRegion : s8 {
    None = -1,
    Private = 0,
    WW = 1,
    NA = 2,
    EU = 3,
    JP = 4,
    KOR = 5,
    // Not a real region: asks wfc-server for a room that replays a recorded race.
    Replay = 6,
};

// different race packet types, currently we check the first byte (which should be reconsidered at
// some point) for the type of packet
enum class PacketType : s8 {
    RacePacket = 0xB,
};

void setMKWServerAddress(u32 addr, u16 port);

void resetMKWServerInfo();

bool applyMKWServerHeader(void *packet, u8 myAid);

u64 getSearchId();

bool hasMKWServerAddress();

// This function has a size param because race frames can differ in size depending on the local
// player count.
bool sendRaceFrame(const RaceFrame *raceFrame, u32 size);

bool sendTimePacket(u16 magic, u16 time);

void sendReadyPacket();

bool sendConfig(const ConfigPacket &configPacket, s32 packetSize);

PingTime getPing();

bool trySendRacePacketToMKWServer(const void *data, u32 size);

bool verifySearchIdMagic(const u8 *packet, u32 size);

bool handleSearchIdPacket(const u8 *packet, u32 size);

void sendPong();

void setPingTime(const u8 *message);

bool sendMessageToQR2(const u8 *data, u32 size);

// Set by the Replays button: the next public room search asks for a replay room.
extern bool s_watchReplay;

// Set by the Create Mogi button: the next room created (Create Room) is a mogi.
extern bool s_createMogi;

// Set when a replay is picked: the selection countdown the game shows on joining a room is
// run out at once, so it picks a character, vehicle and drift type by itself (Page::calc).
extern bool s_skipCharacterSelect;
} // namespace MKWServer
