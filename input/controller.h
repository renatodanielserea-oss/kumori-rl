#pragma once
#include "core/input_state.h"

#ifdef _WIN32
#include <windows.h>
// ViGEmBus client headers — install ViGEmBus driver + ViGEmClient SDK
// https://github.com/nefarius/ViGEmBus
// https://github.com/nefarius/ViGEmClient
struct _VIGEM_CLIENT;
struct _VIGEM_TARGET;
typedef _VIGEM_CLIENT* PVIGEM_CLIENT;
typedef _VIGEM_TARGET* PVIGEM_TARGET;
#endif

namespace kumori {

class VirtualController {
public:
    VirtualController();
    ~VirtualController();

    bool initialize();
    void shutdown();
    bool is_connected() const;

    // Send controller input to the virtual gamepad
    bool send(const ControllerInput& input);

    // Release all inputs (neutral state)
    bool release();

private:
#ifdef _WIN32
    PVIGEM_CLIENT client_ = nullptr;
    PVIGEM_TARGET pad_ = nullptr;
#endif
    bool connected_ = false;

    // Convert -1..1 float to Xbox thumbstick range (-32768..32767)
    static short float_to_thumb(float value);

    // Convert 0..1 float to Xbox trigger range (0..255)
    static unsigned char float_to_trigger(float value);
};

} // namespace kumori
