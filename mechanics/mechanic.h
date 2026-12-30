#pragma once
#include "core/game_state.h"
#include "core/input_state.h"

namespace kumori {

enum class MechanicState {
    Running,
    Finished,
    Failed
};

// Base interface for all mechanics
class Mechanic {
public:
    virtual ~Mechanic() = default;
    virtual ControllerInput step(const GameState& state, float dt) = 0;
    virtual MechanicState status() const = 0;
    virtual const char* name() const = 0;
};

} // namespace kumori
