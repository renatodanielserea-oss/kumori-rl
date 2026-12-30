#include "input/controller.h"
#include <algorithm>
#include <cmath>

// ViGEmClient API — dynamically loaded at runtime
// User must install ViGEmBus driver: https://github.com/nefarius/ViGEmBus/releases
// And ViGEmClient library

#ifdef _WIN32
#include <windows.h>

// Minimal ViGEmClient type definitions for dynamic loading
typedef unsigned long VIGEM_ERROR;
#define VIGEM_SUCCESS(x) ((x) == 0x20000000)

typedef PVIGEM_CLIENT (__cdecl* fn_vigem_alloc)();
typedef void (__cdecl* fn_vigem_free)(PVIGEM_CLIENT);
typedef VIGEM_ERROR (__cdecl* fn_vigem_connect)(PVIGEM_CLIENT);
typedef void (__cdecl* fn_vigem_disconnect)(PVIGEM_CLIENT);
typedef PVIGEM_TARGET (__cdecl* fn_vigem_target_x360_alloc)();
typedef void (__cdecl* fn_vigem_target_free)(PVIGEM_TARGET);
typedef VIGEM_ERROR (__cdecl* fn_vigem_target_add)(PVIGEM_CLIENT, PVIGEM_TARGET);
typedef VIGEM_ERROR (__cdecl* fn_vigem_target_remove)(PVIGEM_CLIENT, PVIGEM_TARGET);

#pragma pack(push, 1)
struct XUSB_REPORT {
    unsigned short wButtons;
    unsigned char  bLeftTrigger;
    unsigned char  bRightTrigger;
    short          sThumbLX;
    short          sThumbLY;
    short          sThumbRX;
    short          sThumbRY;
};
#pragma pack(pop)

typedef VIGEM_ERROR (__cdecl* fn_vigem_target_x360_update)(PVIGEM_CLIENT, PVIGEM_TARGET, XUSB_REPORT);

// Xbox button flags
#define XUSB_GAMEPAD_A            0x1000
#define XUSB_GAMEPAD_B            0x2000
#define XUSB_GAMEPAD_X            0x4000
#define XUSB_GAMEPAD_Y            0x8000
#define XUSB_GAMEPAD_LEFT_SHOULDER  0x0100
#define XUSB_GAMEPAD_RIGHT_SHOULDER 0x0200

static HMODULE vigem_dll = nullptr;
static fn_vigem_alloc pAlloc = nullptr;
static fn_vigem_free pFree = nullptr;
static fn_vigem_connect pConnect = nullptr;
static fn_vigem_disconnect pDisconnect = nullptr;
static fn_vigem_target_x360_alloc pTargetAlloc = nullptr;
static fn_vigem_target_free pTargetFree = nullptr;
static fn_vigem_target_add pTargetAdd = nullptr;
static fn_vigem_target_remove pTargetRemove = nullptr;
static fn_vigem_target_x360_update pUpdate = nullptr;

static bool load_vigem() {
    if (vigem_dll) return true;

    vigem_dll = LoadLibraryA("ViGEmClient.dll");
    if (!vigem_dll) return false;

    pAlloc       = (fn_vigem_alloc)GetProcAddress(vigem_dll, "vigem_alloc");
    pFree        = (fn_vigem_free)GetProcAddress(vigem_dll, "vigem_free");
    pConnect     = (fn_vigem_connect)GetProcAddress(vigem_dll, "vigem_connect");
    pDisconnect  = (fn_vigem_disconnect)GetProcAddress(vigem_dll, "vigem_disconnect");
    pTargetAlloc = (fn_vigem_target_x360_alloc)GetProcAddress(vigem_dll, "vigem_target_x360_alloc");
    pTargetFree  = (fn_vigem_target_free)GetProcAddress(vigem_dll, "vigem_target_free");
    pTargetAdd   = (fn_vigem_target_add)GetProcAddress(vigem_dll, "vigem_target_add");
    pTargetRemove = (fn_vigem_target_remove)GetProcAddress(vigem_dll, "vigem_target_remove");
    pUpdate      = (fn_vigem_target_x360_update)GetProcAddress(vigem_dll, "vigem_target_x360_update");

    return pAlloc && pFree && pConnect && pDisconnect && pTargetAlloc &&
           pTargetFree && pTargetAdd && pTargetRemove && pUpdate;
}
#endif

namespace kumori {

VirtualController::VirtualController() {}

VirtualController::~VirtualController() {
    shutdown();
}

bool VirtualController::initialize() {
#ifdef _WIN32
    if (!load_vigem()) return false;

    client_ = pAlloc();
    if (!client_) return false;

    if (!VIGEM_SUCCESS(pConnect(client_))) {
        pFree(client_);
        client_ = nullptr;
        return false;
    }

    pad_ = pTargetAlloc();
    if (!pad_) {
        pDisconnect(client_);
        pFree(client_);
        client_ = nullptr;
        return false;
    }

    if (!VIGEM_SUCCESS(pTargetAdd(client_, pad_))) {
        pTargetFree(pad_);
        pad_ = nullptr;
        pDisconnect(client_);
        pFree(client_);
        client_ = nullptr;
        return false;
    }

    connected_ = true;
    return true;
#else
    return false;
#endif
}

void VirtualController::shutdown() {
#ifdef _WIN32
    if (pad_ && client_) {
        release();
        pTargetRemove(client_, pad_);
        pTargetFree(pad_);
        pad_ = nullptr;
    }
    if (client_) {
        pDisconnect(client_);
        pFree(client_);
        client_ = nullptr;
    }
#endif
    connected_ = false;
}

bool VirtualController::is_connected() const {
    return connected_;
}

bool VirtualController::send(const ControllerInput& input) {
#ifdef _WIN32
    if (!connected_) return false;

    XUSB_REPORT report{};

    // RL default bindings (Xbox controller):
    // Left stick = steer + pitch/yaw (when aerial)
    // A = jump
    // B = boost
    // X = powerslide / air roll
    // RT = throttle (forward)
    // LT = throttle (reverse)

    // Left stick: steer (X) and pitch (Y)
    // On ground: steer uses left stick X
    // In air: pitch uses left stick Y, yaw uses left stick X
    report.sThumbLX = float_to_thumb(input.steer != 0.f ? input.steer : input.yaw);
    report.sThumbLY = float_to_thumb(-input.pitch); // inverted: up on stick = nose up = negative pitch

    // Triggers for throttle
    if (input.throttle > 0.f) {
        report.bRightTrigger = float_to_trigger(input.throttle);
    } else if (input.throttle < 0.f) {
        report.bLeftTrigger = float_to_trigger(-input.throttle);
    }

    // Buttons
    if (input.jump)      report.wButtons |= XUSB_GAMEPAD_A;
    if (input.boost)     report.wButtons |= XUSB_GAMEPAD_B;
    if (input.handbrake) report.wButtons |= XUSB_GAMEPAD_X;

    // Air roll: hold LB + left stick for directional air roll
    // Or just use X for default air roll
    if (input.roll != 0.f) {
        report.wButtons |= XUSB_GAMEPAD_X; // air roll modifier
        report.sThumbLX = float_to_thumb(input.roll); // roll direction
    }

    return VIGEM_SUCCESS(pUpdate(client_, pad_, report));
#else
    return false;
#endif
}

bool VirtualController::release() {
#ifdef _WIN32
    if (!connected_) return false;
    XUSB_REPORT report{};
    return VIGEM_SUCCESS(pUpdate(client_, pad_, report));
#else
    return false;
#endif
}

short VirtualController::float_to_thumb(float value) {
    value = std::clamp(value, -1.f, 1.f);
    if (value >= 0.f) return static_cast<short>(value * 32767.f);
    return static_cast<short>(value * 32768.f);
}

unsigned char VirtualController::float_to_trigger(float value) {
    return static_cast<unsigned char>(std::clamp(value, 0.f, 1.f) * 255.f);
}

} // namespace kumori
