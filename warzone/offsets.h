#pragma once
#include <cstdint>

// =========================================================================
// WARZONE (IW ENGINE) MEMORY OFFSETS
// =========================================================================
// ALL values set to 0x0 = PLACEHOLDER. You MUST fill these in.
//
// Warzone runs on the IW 9.0 engine. Offsets change with every patch.
// Use ReClass.NET, x64dbg, or a community dumper to find them.
//
// The game uses heavy pointer encryption (XOR chains with PEB base,
// bit rotations, per-index keys). The decrypt functions in reader.cpp
// must be reversed per-patch.
//
// Warzone supports up to 150 players in Battle Royale.
// Resurgence modes cap at ~50.
// =========================================================================

namespace warzone::offsets {

constexpr const char* GAME_EXE    = "cod.exe";
constexpr const char* GAME_MODULE = "cod.exe";

// Max players — Warzone BR supports 150, Resurgence ~50
constexpr int MAX_PLAYERS = 155;

// ---- Top-level pointers (from module base) ----

constexpr uint64_t CLIENT_INFO              = 0x0;
constexpr uint64_t CLIENT_INFO_BASE         = 0x0;
constexpr uint64_t REFDEF                   = 0x0;
constexpr uint64_t NAME_ARRAY               = 0x0;
constexpr uint64_t NAME_ARRAY_STRIDE        = 0x0;

// ---- Entity / client array ----

constexpr uint64_t CLIENT_INFO_ARRAY        = 0x0;
constexpr uint64_t CLIENT_STRIDE            = 0x0;

// ---- Per-entity offsets (from entity base) ----

constexpr uint32_t ENTITY_VALID             = 0x0;
constexpr uint32_t ENTITY_TEAM              = 0x0;
constexpr uint32_t ENTITY_POSITION          = 0x0;
constexpr uint32_t ENTITY_ALIVE             = 0x0;
constexpr uint32_t ENTITY_STANCE            = 0x0;
constexpr uint32_t ENTITY_ADS               = 0x0;  // is aiming down sights

// ---- Bone system ----

constexpr uint64_t BONE_BASE                = 0x0;
constexpr uint32_t BONE_INDEX               = 0x0;
constexpr uint64_t BONE_STRIDE              = 0x150;

constexpr uint32_t BONE_HEAD                = 7;
constexpr uint32_t BONE_NECK                = 6;
constexpr uint32_t BONE_CHEST               = 5;
constexpr uint32_t BONE_UPPER_CHEST         = 4;
constexpr uint32_t BONE_PELVIS              = 2;

// ---- View / aim ----

constexpr uint64_t VIEW_ANGLES              = 0x0;
constexpr uint32_t REFDEF_VIEW_ORIGIN       = 0x0;
constexpr uint32_t REFDEF_VIEW_AXIS         = 0x0;
constexpr uint32_t REFDEF_FOV               = 0x0;  // current camera FOV

// ---- Local player state ----

constexpr uint64_t LOCAL_IS_ADS             = 0x0;  // aiming down sights flag
constexpr uint64_t LOCAL_IS_FIRING          = 0x0;  // weapon firing flag

// ---- Encryption keys (reverse per-patch) ----

constexpr uint64_t ENCRYPT_KEY_1            = 0x0;
constexpr uint64_t ENCRYPT_KEY_2            = 0x0;
constexpr uint64_t ENCRYPT_PEB_OFFSET       = 0x0;

} // namespace warzone::offsets
