#include "input/mouse.h"

namespace kumori::wz {

void MouseInput::move(float dx, float dy) {
    if (dx == 0.f && dy == 0.f) return;
    send_input(dx, dy, MOUSEEVENTF_MOVE);
}

void MouseInput::click(int button) {
    press(button);
    Sleep(10);
    release(button);
}

void MouseInput::press(int button) {
    DWORD flags = (button == 0) ? MOUSEEVENTF_LEFTDOWN : MOUSEEVENTF_RIGHTDOWN;
    send_input(0, 0, flags);
}

void MouseInput::release(int button) {
    DWORD flags = (button == 0) ? MOUSEEVENTF_LEFTUP : MOUSEEVENTF_RIGHTUP;
    send_input(0, 0, flags);
}

void MouseInput::send_input(float dx, float dy, DWORD flags) {
    INPUT input{};
    input.type = INPUT_MOUSE;
    input.mi.dx = static_cast<LONG>(dx);
    input.mi.dy = static_cast<LONG>(dy);
    input.mi.dwFlags = flags;
    SendInput(1, &input, sizeof(INPUT));
}

} // namespace kumori::wz
