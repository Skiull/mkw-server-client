#pragma once

#include <Common.hh>

#include <game/net/records/User.hh>
#include <game/system/InputManager.hh>
#include <game/system/RaceConfig.hh>
#include <game/system/RaceManager.hh>
#include <game/ui/SectionManager.hh>
#include <game/util/Registry.hh>

extern "C" {
#include <revolution.h>
}

namespace MKWServer {

static constexpr u16 ConfigMagic = 0x4346;

struct __attribute__((packed)) Race {
    Race(const System::RaceConfig::Scenario &scenario)
        : course(scenario.courseId), engineClass(scenario.engineClass), gameMode(scenario.gameMode),
          battleType(static_cast<Registry::BattleType>(scenario.battleType)),
          modeFlags(static_cast<Registry::ModeFlags>(scenario.modeFlags & 0xff)), seed1(scenario.seed1) {}
    Registry::Course course : 8;
    Registry::EngineClass engineClass : 8;
    Registry::GameMode gameMode : 8;
    Registry::BattleType battleType : 8;
    Registry::ModeFlags modeFlags : 8;
    u32 seed1;
};
static_assert(sizeof(Race) == 0x9);

struct __attribute__((packed)) Aid {
    Aid() = default;
    Aid(const Net::UserRecord *user, u32 seed2)
        : regionLine(user->regionLine), rflWifiData(user->wifiData), seed2(seed2) {}

    Registry::RegionLine regionLine : 8;
    RFLWifiData rflWifiData;
    u32 seed2;
};
static_assert(sizeof(Aid) == 0xa5);

struct __attribute__((packed)) Player {
    Player() = default;
    Player(u8 playerId, u8 aid, u8 localPlayerId, const System::RaceConfig::Player &player)
        : playerId(playerId), aid(aid), character(static_cast<Registry::Character>(player.characterId)),
          vehicle(static_cast<Registry::Vehicle>(player.vehicleId)),
          team(static_cast<Registry::Team>(player.team)), startingSpot(player.startingSpot),
          driftType(System::RaceManager::Instance()->player(playerId)->padProxy()->driftType()),
          rankIconId(UI::SectionManager::Instance()->sectionParams()->getRankIconId(localPlayerId)),
          points(player.prevScore), rating(Net::UserHandler::Instance()->getRating()) {}

    u8 playerId;
    u8 aid;
    Registry::Character character : 8;
    Registry::Vehicle vehicle : 8;
    Registry::Team team : 8;
    u8 startingSpot;
    Registry::DriftType driftType : 8;
    u8 rankIconId;
    u16 points;
    u16 rating;
};
static_assert(sizeof(Player) == 0xc);

struct __attribute__((packed)) ConfigPacket {
    ConfigPacket(const Race &race, const Aid &aid) : race(race), aid(aid), players{} {}

    static s32 CalcPacketSize(u8 localPlayerCount) {
        return localPlayerCount == 2 ? sizeof(ConfigPacket) : sizeof(ConfigPacket) - sizeof(Player);
    }

    u16 magic = ConfigMagic;
    Race race;
    Aid aid;
    Player players[2];
};
static_assert(sizeof(ConfigPacket) == 0xc8);

} // namespace MKWServer
