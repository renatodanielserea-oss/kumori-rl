#pragma once
#include <windows.h>

namespace kumori::wz {

class MouseInput {
public:
    void move(float dx, float dy);
    void click(int button = 0);
    void press(int button = 0);
    void release(int button = 0);

private:
    void send_input(float dx, float dy, DWORD flags = MOUSEEVENTF_MOVE);
};

} // namespace kumori::wz
