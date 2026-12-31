#pragma once
#include <cstdint>

// =========================================================================
// MW4 (IW ENGINE) MEMORY OFFSETS
// =========================================================================
// ALL values set to 0x0 = PLACEHOLDER. You MUST fill these in.
//
// HOW TO GET OFFSETS:
//   The IW engine shuffles offsets every patch. Use a dumper or RE tool:
//     - ReClass.NET for structure mapping
//     - x64dbg + Cheat Engine for pointer tracing
//     - IDA Pro / Ghidra for static analysis
//
//   The game executable is typically cod.exe or mw4.exe depending on
//   launcher. Module name may vary — update GAME_MODULE below.
//
// GENERAL IW ENGINE LAYOUT:
//   The game stores a ClientInfo structure that contains the local
//   player's encrypted base pointer. Entity list (refdef) holds all
//   players. Bone matrices are stored per-entity in a bone cache.
//   ViewAngles live in the client active structure.
// =========================================================================

namespace mw4::offsets {

// Process / module name — update if the exe name changes between patches
constexpr const char* GAME_EXE    = "cod.exe";
constexpr const char* GAME_MODULE = "cod.exe";

// ---- Top-level pointers ----

// ClientInfo base — the root structure for the local client
// Found by tracing the local player pointer chain
constexpr uint64_t CLIENT_INFO              = 0x0;

// ClientInfo → ClientBase (encrypted pointer to local player entity)
constexpr uint64_t CLIENT_INFO_BASE         = 0x0;

// Refdef / camera structure — contains view origin and axis
constexpr uint64_t REFDEF                   = 0x0;

// ---- Entity list ----

// Base of the entity/client array — each entry is stride CLIENT_STRIDE apart
constexpr uint64_t CLIENT_INFO_ARRAY        = 0x0;

// Stride between entries in the client array
constexpr uint64_t CLIENT_STRIDE            = 0x0;

// ---- Per-entity offsets (from entity base) ----

// Entity → valid flag (int32, nonzero = alive and in-game)
constexpr uint32_t ENTITY_VALID             = 0x0;

// Entity → team id (int32)
constexpr uint32_t ENTITY_TEAM              = 0x0;

// Entity → position (vec3 — 3 floats)
constexpr uint32_t ENTITY_POSITION          = 0x0;

// Entity → is alive (int32 or uint8)
constexpr uint32_t ENTITY_ALIVE             = 0x0;

// Entity → stance (standing/crouching/prone) — affects bone heights
constexpr uint32_t ENTITY_STANCE            = 0x0;

// ---- Bone system ----

// Bone matrix base — global pointer to the bone cache
constexpr uint64_t BONE_BASE                = 0x0;

// Per-entity bone index (from entity base) — indexes into bone cache
constexpr uint32_t BONE_INDEX               = 0x0;

// Stride per bone entry (typically 0x150 for 4x4 matrix + padding)
constexpr uint64_t BONE_STRIDE              = 0x150;

// Head bone index in the skeleton
constexpr uint32_t BONE_HEAD                = 7;
// Neck bone
constexpr uint32_t BONE_NECK                = 6;
// Chest bone
constexpr uint32_t BONE_CHEST               = 5;

// ---- View / aim ----

// ViewAngles — the local player's current aim angles (vec2: pitch, yaw)
// This is what we read and write for silent aim
constexpr uint64_t VIEW_ANGLES              = 0x0;

// Refdef → view origin (vec3 — camera/eye position)
constexpr uint32_t REFDEF_VIEW_ORIGIN       = 0x0;

// Refdef → view axis (3x vec3 — forward/right/up)
constexpr uint32_t REFDEF_VIEW_AXIS         = 0x0;

// ---- Weapon / input state ----

// Is the player currently firing (checked via weapon state or input)
// Can also be detected by monitoring GetAsyncKeyState(VK_LBUTTON)
constexpr uint64_t WEAPON_FIRING            = 0x0;

// Weapon spread / inaccuracy — useful for adjusting aim point
constexpr uint32_t WEAPON_SPREAD            = 0x0;

// ---- Encryption ----
// IW engine uses pointer encryption on most critical structures.
// The decryption routine must be reversed per-patch.
// Below are the XOR keys / rotation values used in the decrypt chain.
// Set these after reversing the current patch's decrypt function.

constexpr uint64_t ENCRYPT_KEY_1            = 0x0;
constexpr uint64_t ENCRYPT_KEY_2            = 0x0;
constexpr uint64_t ENCRYPT_PEB_OFFSET       = 0x0;

// ---- Pattern signatures (optional — use if offset dumping is unavailable) ----
namespace sigs {
    // ClientInfo access pattern
    constexpr const char* CLIENT_INFO_SIG = "";

    // ViewAngles write pattern
    constexpr const char* VIEW_ANGLE_SIG  = "";

    // Bone cache access pattern
    constexpr const char* BONE_BASE_SIG   = "";
}

} // namespace mw4::offsets
