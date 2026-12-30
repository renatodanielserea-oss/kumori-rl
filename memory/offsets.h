#pragma once
#include <cstdint>

// IMPORTANT: These offsets are for Rocket League (UE4) and MUST be updated
// when the game patches. Use a dumper (e.g., Dumper-7) on each update.
// Last verified: PLACEHOLDER — update before use.

namespace kumori::offsets {

// GObjects / GNames base addresses (found via pattern scan)
// These are relative to RocketLeague.exe base
constexpr uint64_t GNAMES  = 0x0; // UPDATE: pattern scan at runtime
constexpr uint64_t GOBJECTS = 0x0; // UPDATE: pattern scan at runtime

// UWorld
constexpr uint64_t UWORLD = 0x0; // UPDATE: sig scan for UWorld pointer

// UWorld → members
constexpr uint32_t UWORLD_GAME_STATE     = 0x0; // UWorld → GameState
constexpr uint32_t UWORLD_OWNING_GAME    = 0x0; // UWorld → OwningGameInstance

// GameState
constexpr uint32_t GS_CARS_ARRAY       = 0x0; // GameState → Cars TArray
constexpr uint32_t GS_BALL             = 0x0; // GameState → Ball
constexpr uint32_t GS_GAME_TIME        = 0x0; // GameState → GameTimeRemaining
constexpr uint32_t GS_IS_OVERTIME      = 0x0;
constexpr uint32_t GS_BLUE_SCORE       = 0x0;
constexpr uint32_t GS_ORANGE_SCORE     = 0x0;
constexpr uint32_t GS_IS_KICKOFF       = 0x0;

// ACar (ACarPawn / AVehicle)
constexpr uint32_t CAR_POSITION        = 0x0; // from RootComponent → RelativeLocation
constexpr uint32_t CAR_VELOCITY        = 0x0;
constexpr uint32_t CAR_ANGULAR_VEL     = 0x0;
constexpr uint32_t CAR_ROTATION        = 0x0; // FRotator
constexpr uint32_t CAR_BOOST_AMOUNT    = 0x0; // BoostComponent → CurrentBoostAmount
constexpr uint32_t CAR_ON_GROUND       = 0x0;
constexpr uint32_t CAR_HAS_JUMPED      = 0x0;
constexpr uint32_t CAR_HAS_DODGED      = 0x0;
constexpr uint32_t CAR_HAS_FLIP        = 0x0;
constexpr uint32_t CAR_IS_DEMOLISHED   = 0x0;
constexpr uint32_t CAR_TEAM            = 0x0;
constexpr uint32_t CAR_SUPERSONIC      = 0x0;
constexpr uint32_t CAR_JUMP_TIME       = 0x0;
constexpr uint32_t CAR_BOOST_COMPONENT = 0x0;
constexpr uint32_t CAR_ROOT_COMPONENT  = 0x0;
constexpr uint32_t CAR_PLAYER_STATE    = 0x0;

// ABall
constexpr uint32_t BALL_POSITION       = 0x0;
constexpr uint32_t BALL_VELOCITY       = 0x0;
constexpr uint32_t BALL_ANGULAR_VEL    = 0x0;

// Boost pads
constexpr uint32_t BOOST_PAD_POSITION  = 0x0;
constexpr uint32_t BOOST_PAD_IS_BIG    = 0x0;
constexpr uint32_t BOOST_PAD_IS_ACTIVE = 0x0;
constexpr uint32_t BOOST_PAD_TIMER     = 0x0;

// Pattern signatures for runtime scanning
// These find the pointer indirections even after game updates
namespace sigs {
    // UWorld pointer: 48 8B 05 ?? ?? ?? ?? 48 8B 88 ?? ?? ?? ?? 48 85 C9 74 06 48 8B 49
    constexpr const char* UWORLD_SIG = "48 8B 05 ?? ?? ?? ?? 48 8B 88 ?? ?? ?? ?? 48 85 C9 74 06 48 8B 49";

    // GNames: 48 8D 05 ?? ?? ?? ?? EB 16
    constexpr const char* GNAMES_SIG = "48 8D 05 ?? ?? ?? ?? EB 16";

    // GObjects: 48 8B 05 ?? ?? ?? ?? 48 8B 0C C8 48 8D 04 D1
    constexpr const char* GOBJECTS_SIG = "48 8B 05 ?? ?? ?? ?? 48 8B 0C C8 48 8D 04 D1";
}

} // namespace kumori::offsets
