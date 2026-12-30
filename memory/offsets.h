#pragma once
#include <cstdint>

// =========================================================================
// ROCKET LEAGUE MEMORY OFFSETS
// =========================================================================
// ALL values set to 0x0 = PLACEHOLDER. You MUST fill these in.
//
// HOW TO GET OFFSETS:
//   1. Download Dumper-7: https://github.com/Developer-DX/Dumper-7
//   2. Run it while Rocket League is open
//   3. It outputs SDK headers to a folder. Open them and find the
//      field offsets listed below.
//
// DUMPER-7 OUTPUT FILES TO LOOK IN:
//   SDK/Engine_classes.h          → UWorld, GameState, PlayerController
//   SDK/Engine_structs.h          → FVector, FRotator base offsets
//   SDK/TAGame_classes.h          → Car_TA, Ball_TA, CarComponent_Boost_TA
//   SDK/TAGame_structs.h          → TA-specific structs
//   SDK/CoreUObject_classes.h     → AActor base (position/velocity)
//
// Each offset below shows:  [Dumper-7 class] → [field name]
// The hex value is the byte offset from the start of that class instance.
// =========================================================================

namespace kumori::offsets {

// GNames / GObjects — found via pattern scan at runtime (see sigs below)
constexpr uint64_t GNAMES   = 0x0;
constexpr uint64_t GOBJECTS = 0x0;

// UWorld — found via pattern scan
constexpr uint64_t UWORLD = 0x0;

// UWorld → members
// [UWorld] → GameState (look for "AuthorityGameMode" nearby in Engine_classes.h)
constexpr uint32_t UWORLD_GAME_STATE     = 0x0;
// [UWorld] → OwningGameInstance
constexpr uint32_t UWORLD_OWNING_GAME    = 0x0;

// GameState (TAGame/GameState_TA or Engine/GameStateBase)
// [AGameState_TA] → Cars (TArray<ACar_TA*>)
constexpr uint32_t GS_CARS_ARRAY       = 0x0;
// [AGameState_TA] → GameBalls[0] or Ball
constexpr uint32_t GS_BALL             = 0x0;
// [AGameState_TA] → GameTimeRemaining (float)
constexpr uint32_t GS_GAME_TIME        = 0x0;
// [AGameState_TA] → bOverTime (uint8/bool)
constexpr uint32_t GS_IS_OVERTIME      = 0x0;
// [AGameState_TA] → Teams[0].Score (int32) — blue
constexpr uint32_t GS_BLUE_SCORE       = 0x0;
// [AGameState_TA] → Teams[1].Score (int32) — orange
constexpr uint32_t GS_ORANGE_SCORE     = 0x0;
// [AGameState_TA] → bRoundActive inverted, or countdown == 0
constexpr uint32_t GS_IS_KICKOFF       = 0x0;

// Car (ACar_TA inherits AVehicle_TA inherits APawn inherits AActor)
// Position/Velocity come from the RootComponent (USceneComponent)
// [AActor] → RootComponent → RelativeLocation (FVector: 3 floats)
constexpr uint32_t CAR_POSITION        = 0x0;
// [AActor] → ReplicatedMovement.LinearVelocity or RBState velocity
constexpr uint32_t CAR_VELOCITY        = 0x0;
// [AVehicle_TA] → RBState.AngularVelocity
constexpr uint32_t CAR_ANGULAR_VEL     = 0x0;
// [AActor] → RootComponent → RelativeRotation (FRotator: pitch/yaw/roll)
constexpr uint32_t CAR_ROTATION        = 0x0;
// [ACarComponent_Boost_TA] → CurrentBoostAmount (float 0.0-1.0)
constexpr uint32_t CAR_BOOST_AMOUNT    = 0x0;
// [AVehicle_TA] → bOnGround (uint8)
constexpr uint32_t CAR_ON_GROUND       = 0x0;
// [AVehicle_TA] → bJumped (uint8)
constexpr uint32_t CAR_HAS_JUMPED      = 0x0;
// [AVehicle_TA] → bDoubleJumped (uint8)
constexpr uint32_t CAR_HAS_DODGED      = 0x0;
// Not directly stored — derived from bDoubleJumped + jump timer
constexpr uint32_t CAR_HAS_FLIP        = 0x0;
// [AVehicle_TA] → bDemolished (uint8)
constexpr uint32_t CAR_IS_DEMOLISHED   = 0x0;
// [APawn] → PlayerReplicationInfo → Team → TeamIndex (int32, 0=blue 1=orange)
constexpr uint32_t CAR_TEAM            = 0x0;
// [ACar_TA] → bSuperSonic (uint8)
constexpr uint32_t CAR_SUPERSONIC      = 0x0;
// [AVehicle_TA] → JumpTimer or time since bJumped became true
constexpr uint32_t CAR_JUMP_TIME       = 0x0;
// [ACar_TA] → BoostComponent (pointer to ACarComponent_Boost_TA)
constexpr uint32_t CAR_BOOST_COMPONENT = 0x0;
// [AActor] → RootComponent (pointer to USceneComponent)
constexpr uint32_t CAR_ROOT_COMPONENT  = 0x0;
// [APawn] → PlayerState (pointer to APlayerState)
constexpr uint32_t CAR_PLAYER_STATE    = 0x0;
// [APlayerState] → bIsLocalPlayer (uint8) — only set on the local player's state
constexpr uint32_t CAR_IS_LOCAL_PLAYER = 0x0;

// Player Controller — for local car detection
// [APlayerController] → Pawn (pointer to possessed APawn/ACar)
constexpr uint32_t PC_PAWN             = 0x0;
// UGameInstance → LocalPlayers[0] → PlayerController chain
constexpr uint32_t PC_LOCAL_PLAYER     = 0x0;

// Ball (ABall_TA inherits AVehicle_TA inherits AActor)
// Same pattern as car — position from RootComponent
// [ABall_TA] → RootComponent → RelativeLocation
constexpr uint32_t BALL_POSITION       = 0x0;
// [ABall_TA] → RBState.LinearVelocity or ReplicatedMovement
constexpr uint32_t BALL_VELOCITY       = 0x0;
// [ABall_TA] → RBState.AngularVelocity
constexpr uint32_t BALL_ANGULAR_VEL    = 0x0;

// Boost pads (AVehiclePickup_Boost_TA)
// Not critical — positions are hardcoded. Active state is nice-to-have.
constexpr uint32_t BOOST_PAD_POSITION  = 0x0;
constexpr uint32_t BOOST_PAD_IS_BIG    = 0x0;
// [AVehiclePickup_Boost_TA] → bPickedUp (inverted = is_active)
constexpr uint32_t BOOST_PAD_IS_ACTIVE = 0x0;
// [AVehiclePickup_Boost_TA] → RespawnDelay timer
constexpr uint32_t BOOST_PAD_TIMER     = 0x0;

// =========================================================================
// PATTERN SIGNATURES — these find pointers at runtime even after patches.
// If the bot fails to attach after a game update, verify these sigs with
// a disassembler (IDA/Ghidra/x64dbg) on the new RocketLeague.exe.
// =========================================================================
namespace sigs {
    // UWorld: mov rax, [RIP+??] — the global UWorld pointer
    constexpr const char* UWORLD_SIG = "48 8B 05 ?? ?? ?? ?? 48 8B 88 ?? ?? ?? ?? 48 85 C9 74 06 48 8B 49";

    // GNames: lea rax, [RIP+??] — FNamePool
    constexpr const char* GNAMES_SIG = "48 8D 05 ?? ?? ?? ?? EB 16";

    // GObjects: mov rax, [RIP+??] — FUObjectArray
    constexpr const char* GOBJECTS_SIG = "48 8B 05 ?? ?? ?? ?? 48 8B 0C C8 48 8D 04 D1";
}

} // namespace kumori::offsets
