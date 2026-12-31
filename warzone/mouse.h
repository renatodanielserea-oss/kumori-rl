#pragma once

#ifdef _WIN32
#include <windows.h>
#endif

namespace warzone {

// Send a relative mouse movement via SendInput
// This moves the cursor as if the user moved their mouse — the game reads
// it as normal mouse input, not a memory write
inline void send_mouse_delta(int dx, int dy) {
#ifdef _WIN32
    if (dx == 0 && dy == 0) return;

    INPUT input{};
    input.type = INPUT_MOUSE;
    input.mi.dx = dx;
    input.mi.dy = dy;
    input.mi.dwFlags = MOUSEEVENTF_MOVE;
    SendInput(1, &input, sizeof(INPUT));
#endif
}

} // namespace warzone
