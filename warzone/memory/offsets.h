#pragma once
#include <cstdint>

// ============================================================
// MW4 / Warzone memory offsets
// UPDATE AFTER EVERY GAME PATCH — use Reclass + pointer scan
// or a public offset dump for your game version.
//
// These are PLACEHOLDER values. The bot will not work until
// you fill in real offsets from your target game version.
// ============================================================

namespace kumori::wz::offsets {

// Base addresses — found via pattern scan (see sigs namespace)
constexpr uintptr_t CLIENT_INFO           = 0x0;       // UPDATE
constexpr uintptr_t CLIENT_INFO_BASE      = 0x0;       // UPDATE
constexpr uintptr_t CLIENT_BASE           = 0x0;       // UPDATE
constexpr uintptr_t BONE_BASE             = 0x0;       // UPDATE
constexpr uintptr_t REFDEF                = 0x0;       // UPDATE
constexpr uintptr_t NAME_ARRAY            = 0x0;       // UPDATE
constexpr uintptr_t CAMERA_BASE           = 0x0;       // UPDATE
constexpr uintptr_t LOCAL_INDEX           = 0x0;       // UPDATE
constexpr uintptr_t GAME_MODE             = 0x0;       // UPDATE
constexpr uintptr_t MAP_COUNT             = 0x0;       // UPDATE

// Client info struct
constexpr uintptr_t CI_ENTITY_NUM         = 0x0;       // UPDATE

// Client base (entity array stride = 0x0, UPDATE)
constexpr uintptr_t ENTITY_STRIDE         = 0x0;       // UPDATE
constexpr uintptr_t ENTITY_VALID          = 0x0;       // UPDATE
constexpr uintptr_t ENTITY_POS            = 0x0;       // UPDATE
constexpr uintptr_t ENTITY_TEAM           = 0x0;       // UPDATE
constexpr uintptr_t ENTITY_STANCE         = 0x0;       // UPDATE
constexpr uintptr_t ENTITY_DEAD_1         = 0x0;       // UPDATE
constexpr uintptr_t ENTITY_DEAD_2         = 0x0;       // UPDATE
constexpr uintptr_t ENTITY_WEAPON_INDEX   = 0x0;       // UPDATE

// Bone data
constexpr uintptr_t BONE_STRIDE           = 0x0;       // UPDATE
constexpr uintptr_t BONE_POS_OFFSET       = 0x0;       // UPDATE

// Refdef / view matrix
constexpr uintptr_t REFDEF_WIDTH          = 0x0;       // UPDATE
constexpr uintptr_t REFDEF_HEIGHT         = 0x0;       // UPDATE
constexpr uintptr_t REFDEF_VIEW_AXIS      = 0x0;       // UPDATE
constexpr uintptr_t REFDEF_VIEW_ORIGIN    = 0x0;       // UPDATE

// Camera
constexpr uintptr_t CAMERA_POS            = 0x0;       // UPDATE
constexpr uintptr_t CAMERA_ANGLES         = 0x0;       // UPDATE

// Name array
constexpr uintptr_t NAME_ENTRY_STRIDE     = 0x0;       // UPDATE
constexpr uintptr_t NAME_STRING_OFFSET    = 0x0;       // UPDATE

// Max players
constexpr int MAX_PLAYERS = 155;

// Bone indices (IW engine standard, usually stable across patches)
namespace bone {
    constexpr int HEAD       = 7;
    constexpr int NECK       = 6;
    constexpr int CHEST      = 5;
    constexpr int MID_SPINE  = 4;
    constexpr int LOW_SPINE  = 3;
    constexpr int PELVIS     = 2;

    constexpr int LEFT_SHOULDER  = 8;
    constexpr int LEFT_ELBOW     = 9;
    constexpr int LEFT_HAND      = 10;
    constexpr int RIGHT_SHOULDER = 11;
    constexpr int RIGHT_ELBOW    = 12;
    constexpr int RIGHT_HAND     = 13;

    constexpr int LEFT_HIP   = 14;
    constexpr int LEFT_KNEE  = 15;
    constexpr int LEFT_FOOT  = 16;
    constexpr int RIGHT_HIP  = 17;
    constexpr int RIGHT_KNEE = 18;
    constexpr int RIGHT_FOOT = 19;
}

// Pattern signatures for base address scanning
namespace sigs {
    // Byte patterns — update if game re-compiles the functions
    // Format: "AA BB CC ?? DD" where ?? is wildcard
    constexpr const char* CLIENT_INFO_SIG      = "";  // UPDATE
    constexpr const char* REFDEF_SIG           = "";  // UPDATE
    constexpr const char* BONE_BASE_SIG        = "";  // UPDATE
    constexpr const char* NAME_ARRAY_SIG       = "";  // UPDATE
    constexpr const char* CAMERA_SIG           = "";  // UPDATE
}

} // namespace kumori::wz::offsets
